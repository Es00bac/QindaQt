// SPDX-License-Identifier: GPL-3.0-or-later
#include "local_listing_worker.h"

#include "preview/local_preview.h"

#include <QDeadlineTimer>
#include <QMetaObject>
#include <QMutex>
#include <QMutexLocker>
#include <QThreadPool>
#include <QWaitCondition>

#include <algorithm>
#include <utility>

namespace QindaQt::Apps::FileManager {

// AGENT-GUARD: `owner` is cleared under `mutex` by the destructor, and a job
// posts its delivery while holding `mutex`, so a job can never post to a
// destroyed worker; an event already posted to it is discarded by Qt.
struct LocalListingWorker::Shared final {
  QMutex mutex;
  QWaitCondition finished;
  LocalListingWorker *owner = nullptr;
  quint64 current = 0;
  quint64 started = 0;
  std::optional<ListingResult> result;
};

LocalListingWorker::LocalListingWorker(QObject *parent)
    : QObject(parent), m_shared(std::make_shared<Shared>()) {
  m_shared->owner = this;
}

LocalListingWorker::~LocalListingWorker() {
  const QMutexLocker lock(&m_shared->mutex);
  m_shared->owner = nullptr;
  m_shared->current = 0;
}

std::optional<ListingResult>
LocalListingWorker::start(std::shared_ptr<const DirectoryLister> lister, quint64 generation,
                          const QString &path, int budgetMs) {
  Q_ASSERT(lister);
  const quint64 ticket = ++m_ticket;
  ++m_workerReads;
  {
    const QMutexLocker lock(&m_shared->mutex);
    m_shared->current = ticket;
    m_shared->result.reset();
  }
  QThreadPool::globalInstance()->start(
      [shared = m_shared, lister = std::move(lister), ticket, generation, path] {
        {
          const QMutexLocker lock(&shared->mutex);
          if (shared->current != ticket) {
            return;
          }
          shared->started = ticket;
          shared->finished.wakeAll();
        }
        ListingResult result = lister->list(path);
        // Warm the icon-name memo off the GUI thread: MIME glob matching is
        // the most expensive per-row presentation step (~0.1 ms for a name
        // without an extension).
        for (const DirectoryEntry &entry : std::as_const(result.entries)) {
          static_cast<void>(entryIconName(entry));
        }
        const QMutexLocker lock(&shared->mutex);
        if (shared->current != ticket) {
          return; // superseded or cancelled: nobody wants this read
        }
        shared->result = result;
        shared->finished.wakeAll();
        if (LocalListingWorker *owner = shared->owner) {
          QMetaObject::invokeMethod(
              owner,
              [owner, ticket, generation, path, result] {
                owner->deliver(ticket, generation, path, result);
              },
              Qt::QueuedConnection);
        }
      });

  QMutexLocker lock(&m_shared->mutex);
  // AGENT-NOTE: the budget runs from when a pool thread picks the read up,
  // so a briefly saturated pool or a loaded machine does not turn a folder
  // that reads in microseconds into a Loading flash (or a flaky test).
  const QDeadlineTimer pickup(maximumPickupWaitMs);
  while (m_shared->started != ticket && !m_shared->result && m_shared->current == ticket) {
    if (!m_shared->finished.wait(&m_shared->mutex, pickup)) {
      break;
    }
  }
  const QDeadlineTimer deadline(std::max(0, budgetMs));
  while (!m_shared->result && m_shared->current == ticket) {
    if (!m_shared->finished.wait(&m_shared->mutex, deadline)) {
      break;
    }
  }
  if (m_shared->result && m_shared->current == ticket) {
    // Claimed here; the delivery the job also posted is ignored by ticket.
    m_shared->current = 0;
    std::optional<ListingResult> result = std::move(m_shared->result);
    m_shared->result.reset();
    m_deliverable = 0;
    return result;
  }
  m_deliverable = ticket;
  return std::nullopt;
}

void LocalListingWorker::cancel() {
  m_deliverable = 0;
  const QMutexLocker lock(&m_shared->mutex);
  m_shared->current = 0;
  m_shared->result.reset();
}

void LocalListingWorker::deliver(quint64 ticket, quint64 generation, const QString &path,
                                 const ListingResult &result) {
  if (ticket == 0 || ticket != m_deliverable) {
    return;
  }
  m_deliverable = 0;
  {
    const QMutexLocker lock(&m_shared->mutex);
    if (m_shared->current == ticket) {
      m_shared->current = 0;
      m_shared->result.reset();
    }
  }
  emit listingReady(generation, path, result);
}

} // namespace QindaQt::Apps::FileManager

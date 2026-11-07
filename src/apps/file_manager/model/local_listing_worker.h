// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "directory_lister.h"

#include <QObject>
#include <QString>

#include <memory>
#include <optional>

namespace QindaQt::Apps::FileManager {

// ADR-0451: reads one local folder off the GUI thread so a cold disk, a
// waking drive or a slow mount never freezes the window, while a folder that
// reads quickly still appears in the same event-loop turn as the click.
//
// AGENT-CONTRACT: a GUI-thread QObject owned by one NavigationController.
// start() runs `lister->list(path)` on a worker thread, then resolves every
// row's icon name there too (entryIconName() memoizes it, so the GUI-thread
// marshal afterwards is a cache hit). The calling thread waits at most
// `budgetMs` for that work: a result inside the budget is returned and no
// signal follows for it (the budget starts once a pool thread picks the read
// up); otherwise start() returns nullopt and listingReady()
// is emitted later, on this object's thread, with the same generation. Only
// the newest start() can deliver: a later start() or cancel() supersedes it.
// The caller still fences on its own generation and location.
//
// The lister is shared, not borrowed, so a read stuck in the kernel (a hung
// network mount) outlives this object without touching freed memory, and
// destruction never waits for it. The lister must answer
// listsOffThread(path) == true for every path given here.
class LocalListingWorker final : public QObject {
  Q_OBJECT

public:
  // A folder that reads within this shows with no Loading state at all.
  static constexpr int synchronousBudgetMs = 50;
  // The longest wait for a pool thread to pick a read up before the budget
  // starts; past it the folder shows Loading like any slow read.
  static constexpr int maximumPickupWaitMs = 250;

  explicit LocalListingWorker(QObject *parent = nullptr);
  ~LocalListingWorker() override;

  [[nodiscard]] std::optional<ListingResult>
  start(std::shared_ptr<const DirectoryLister> lister, quint64 generation,
        const QString &path, int budgetMs = synchronousBudgetMs);
  void cancel();

  // How many reads ran on a worker thread, for the regression tests that
  // prove the GUI thread never lists a local folder itself.
  [[nodiscard]] quint64 workerReads() const { return m_workerReads; }

signals:
  void listingReady(quint64 generation, const QString &path, const ListingResult &result);

private:
  struct Shared;
  void deliver(quint64 ticket, quint64 generation, const QString &path,
               const ListingResult &result);

  std::shared_ptr<Shared> m_shared;
  quint64 m_ticket = 0;
  // The one ticket whose queued delivery may still be emitted; 0 when the
  // newest read was claimed synchronously or cancelled.
  quint64 m_deliverable = 0;
  quint64 m_workerReads = 0;
};

} // namespace QindaQt::Apps::FileManager

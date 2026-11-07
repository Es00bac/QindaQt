// SPDX-License-Identifier: GPL-3.0-or-later
#include "column_listing.h"

#include "listing_order.h"
#include "preview/local_preview.h"

#include <QDate>
#include <QDeadlineTimer>
#include <QFile>
#include <QMetaObject>
#include <QMutex>
#include <QMutexLocker>
#include <QVariantMap>
#include <QWaitCondition>

#include <sys/stat.h>

#include <optional>
#include <utility>

namespace QindaQt::Apps::FileManager {

// One off-thread folder read. `claimed` is GUI-thread state: set when
// children() took the result inside its budget, so landed() ignores it.
struct ColumnListing::Read {
  QMutex mutex;
  QWaitCondition done;
  std::optional<ListingResult> result;
  Stamp stamp;
  bool claimed = false;
};

namespace {

// What a glimpse row shows or is ordered by; a re-read that changes none of
// it keeps every answer, so no column is reset for nothing.
[[nodiscard]] bool sameRows(const QVector<DirectoryEntry> &a, const QVector<DirectoryEntry> &b) {
  if (a.size() != b.size()) {
    return false;
  }
  for (qsizetype i = 0; i < a.size(); ++i) {
    const DirectoryEntry &x = a.at(i);
    const DirectoryEntry &y = b.at(i);
    if (x.name != y.name || x.isDirectory != y.isDirectory || x.isSymlink != y.isSymlink ||
        x.size != y.size || x.lastModified != y.lastModified || x.kindText != y.kindText) {
      return false;
    }
  }
  return true;
}

} // namespace

std::optional<ColumnListing::Stamp> ColumnListing::stampOf(const QString &path) {
  struct stat status {};
  if (::stat(QFile::encodeName(path).constData(), &status) != 0 || !S_ISDIR(status.st_mode)) {
    return std::nullopt;
  }
  const auto nanoseconds = [](const timespec &time) {
    return static_cast<qint64>(time.tv_sec) * 1'000'000'000LL + time.tv_nsec;
  };
  return Stamp{static_cast<quint64>(status.st_dev), static_cast<quint64>(status.st_ino),
               nanoseconds(status.st_mtim), nanoseconds(status.st_ctim)};
}

ColumnListing::ColumnListing(DirectoryListerPtr lister, QObject *parent)
    : QObject(parent), m_lister(std::move(lister)) {
  Q_ASSERT(m_lister);
  m_pool.setMaxThreadCount(2);
}

ColumnListing::~ColumnListing() {
  *m_closing = true;
  m_pool.clear();
  m_pool.waitForDone();
}

QVariantList ColumnListing::children(const QString &path, bool showHidden,
                                     const QString &sortColumn,
                                     const QString &sortDirection,
                                     bool directoriesFirst) const {
  if (!path.startsWith(QLatin1Char('/'))) {
    return {};
  }
  if (!m_lister->listsOffThread(path)) {
    // A lister bound to the GUI thread: one synchronous read, uncached.
    ++m_reads;
    Folder folder;
    const ListingResult listed = m_lister->list(path);
    if (!listed.ok()) {
      return {};
    }
    folder.entries = listed.entries;
    return rowsFor(folder, showHidden, sortColumn, sortDirection, directoriesFirst);
  }
  const std::optional<Stamp> current = stampOf(path);
  if (!current) {
    m_folders.remove(path);
    return {};
  }
  const Stamp &stamp = *current;
  auto found = m_folders.find(path);
  if (found != m_folders.end() && found->stamp == stamp) {
    if (found->age.isValid() && found->age.elapsed() >= revalidateAfterMs &&
        !m_reading.contains(path)) {
      static_cast<void>(startRead(path, stamp)); // served now, refreshed behind
    }
    return rowsFor(*found, showHidden, sortColumn, sortDirection, directoriesFirst);
  }
  // Unknown, or its entries changed: give a quick read the chance to answer.
  const std::shared_ptr<Read> read = startRead(path, stamp);
  {
    QMutexLocker lock(&read->mutex);
    const QDeadlineTimer deadline(synchronousBudgetMs);
    while (!read->result) {
      if (!read->done.wait(&read->mutex, deadline)) {
        break;
      }
    }
    if (read->result) {
      read->claimed = true;
      const ListingResult result = *read->result;
      const Stamp readStamp = read->stamp;
      lock.unlock();
      m_reading.remove(path);
      store(path, readStamp, result);
      found = m_folders.find(path);
    }
  }
  if (found == m_folders.end()) {
    return {}; // still reading: `revision` moves when it lands
  }
  return rowsFor(*found, showHidden, sortColumn, sortDirection, directoriesFirst);
}

std::shared_ptr<ColumnListing::Read> ColumnListing::startRead(const QString &path,
                                                              const Stamp &stamp) const {
  if (const auto running = m_reading.constFind(path); running != m_reading.cend()) {
    return *running;
  }
  auto read = std::make_shared<Read>();
  read->stamp = stamp;
  m_reading.insert(path, read);
  ++m_reads;
  auto *self = const_cast<ColumnListing *>(this);
  m_pool.start([self, lister = m_lister.get(), path, read, closing = m_closing] {
    if (*closing) {
      return;
    }
    ListingResult result = lister->list(path);
    for (const DirectoryEntry &entry : std::as_const(result.entries)) {
      static_cast<void>(entryIconName(entry)); // warm the memo off the GUI thread
    }
    {
      const QMutexLocker lock(&read->mutex);
      read->result = std::move(result);
      read->done.wakeAll();
    }
    // AGENT-GUARD: safe only because the destructor waits for this pool.
    QMetaObject::invokeMethod(self, [self, path, read] { self->landed(path, read); },
                              Qt::QueuedConnection);
  });
  return read;
}

void ColumnListing::landed(const QString &path, const std::shared_ptr<Read> &read) {
  if (const auto running = m_reading.constFind(path);
      running != m_reading.cend() && *running == read) {
    m_reading.remove(path);
  }
  std::optional<ListingResult> result;
  {
    const QMutexLocker lock(&read->mutex);
    if (read->claimed || !read->result) {
      return;
    }
    result = read->result;
  }
  const auto previous = m_folders.constFind(path);
  const bool changed = previous == m_folders.cend() || !result->ok() ||
                       !sameRows(previous->entries, result->entries);
  store(path, read->stamp, *result);
  if (changed) {
    ++m_revision;
    emit revisionChanged();
  }
}

void ColumnListing::store(const QString &path, const Stamp &stamp,
                          const ListingResult &result) const {
  if (!result.ok()) {
    m_folders.remove(path);
    return;
  }
  if (m_folders.size() >= maximumCachedFolders && !m_folders.contains(path)) {
    m_folders.clear();
  }
  Folder &folder = m_folders[path];
  const bool same = folder.age.isValid() && sameRows(folder.entries, result.entries);
  folder.stamp = stamp;
  folder.age.start();
  if (!same) {
    folder.entries = result.entries;
    folder.rows.clear();
  }
}

QVariantList ColumnListing::rowsFor(Folder &folder, bool showHidden,
                                    const QString &sortColumn,
                                    const QString &sortDirection,
                                    bool directoriesFirst) const {
  const QString key = QStringLiteral("%1\n%2\n%3\n%4")
                          .arg(showHidden)
                          .arg(sortColumn, sortDirection)
                          .arg(directoriesFirst);
  if (const auto cached = folder.rows.constFind(key); cached != folder.rows.cend()) {
    return *cached;
  }
  QVector<DirectoryEntry> entries;
  entries.reserve(folder.entries.size());
  for (const DirectoryEntry &entry : std::as_const(folder.entries)) {
    if (showHidden || !entry.isHidden) {
      entries.append(entry);
    }
  }
  ListingOrder order;
  order.column = sortColumnFromKey(sortColumn);
  order.direction = sortDirection == QLatin1String("descending") ? SortDirection::Descending
                                                                 : SortDirection::Ascending;
  order.directoriesFirst = directoriesFirst;
  sortListing(entries, order, QDate::currentDate());
  QVariantList rows;
  rows.reserve(entries.size());
  for (const DirectoryEntry &entry : std::as_const(entries)) {
    rows.append(QVariantMap{{QStringLiteral("name"), entry.name},
                            {QStringLiteral("path"), entry.absolutePath},
                            {QStringLiteral("isDirectory"), entry.isDirectory},
                            {QStringLiteral("isSymlink"), entry.isSymlink},
                            {QStringLiteral("isHidden"), entry.isHidden},
                            {QStringLiteral("iconName"), entryIconName(entry)}});
  }
  folder.rows.insert(key, rows);
  return rows;
}

} // namespace QindaQt::Apps::FileManager

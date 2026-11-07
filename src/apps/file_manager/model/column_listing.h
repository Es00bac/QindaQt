// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "directory_lister.h"

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QThreadPool>
#include <QVariantList>

#include <atomic>
#include <memory>
#include <optional>

namespace QindaQt::Apps::FileManager {

// ADR-0270: the Columns view's other columns -- the folders above the one
// being browsed, and the contents of a folder selected in it -- and the
// Explorer folder tree's branches. The browsed folder itself is always
// NavigationController's listing; these rows are read-only glimpses that a
// click turns into ordinary navigation.
//
// AGENT-CONTRACT (ADR-0451): GUI-thread QObject. children() answers from a
// small per-folder cache while the folder's own stat stamp (device, inode,
// mtime, ctime) is unchanged; a changed or unknown folder is read on a
// private worker pool, and the call waits at most synchronousBudgetMs for
// it, so a small folder still answers in the same call. A slower read
// answers with the folder's previous rows (or none) and `revision`
// increments when the new rows land; QML bindings read `revision` to ask
// again. A cached answer older than revalidateAfterMs is served at once and
// re-read in the background, so a child's changed size or date (which does
// not touch the folder's stamp) reaches a size- or date-ordered glimpse
// within one read. `revision` only moves when an answer changes, so a
// scrolled column is not reset by an unrelated read. Anything but a readable
// local folder -- a network URL, the Applications place, a missing folder --
// yields an empty list rather than an error; a lister that cannot read off
// the GUI thread is called synchronously, as before. Destruction drops
// queued reads and waits for the one in flight.
class ColumnListing final : public QObject {
  Q_OBJECT
  Q_PROPERTY(quint64 revision READ revision NOTIFY revisionChanged FINAL)

public:
  static constexpr int synchronousBudgetMs = 20;
  static constexpr int revalidateAfterMs = 5000;
  static constexpr int maximumCachedFolders = 64;

  explicit ColumnListing(DirectoryListerPtr lister, QObject *parent = nullptr);
  ~ColumnListing() override;

  // Light rows, [{name, path, isDirectory, isSymlink, isHidden, iconName}],
  // ordered as the window orders its own listing (ListingOrder keys, no
  // grouping) and without dot names unless `showHidden`.
  Q_INVOKABLE [[nodiscard]] QVariantList children(const QString &path, bool showHidden,
                                                  const QString &sortColumn,
                                                  const QString &sortDirection,
                                                  bool directoriesFirst) const;

  [[nodiscard]] quint64 revision() const { return m_revision; }
  // Folder reads started so far, for the cache's regression tests.
  [[nodiscard]] quint64 reads() const { return m_reads; }

signals:
  void revisionChanged();

private:
  struct Stamp {
    quint64 device = 0;
    quint64 inode = 0;
    qint64 modified = 0;
    qint64 changed = 0;
    bool operator==(const Stamp &) const = default;
  };
  struct Folder {
    Stamp stamp;
    QVector<DirectoryEntry> entries;
    QElapsedTimer age;
    QHash<QString, QVariantList> rows; // by ordering key
  };
  struct Read;

  [[nodiscard]] static std::optional<Stamp> stampOf(const QString &path);

  [[nodiscard]] std::shared_ptr<Read> startRead(const QString &path, const Stamp &stamp) const;
  void store(const QString &path, const Stamp &stamp, const ListingResult &result) const;
  void landed(const QString &path, const std::shared_ptr<Read> &read);
  [[nodiscard]] QVariantList rowsFor(Folder &folder, bool showHidden,
                                     const QString &sortColumn,
                                     const QString &sortDirection,
                                     bool directoriesFirst) const;

  DirectoryListerPtr m_lister;
  mutable QHash<QString, Folder> m_folders;
  mutable QHash<QString, std::shared_ptr<Read>> m_reading;
  mutable quint64 m_reads = 0;
  quint64 m_revision = 0;
  std::shared_ptr<std::atomic_bool> m_closing = std::make_shared<std::atomic_bool>(false);
  mutable QThreadPool m_pool;
};

} // namespace QindaQt::Apps::FileManager

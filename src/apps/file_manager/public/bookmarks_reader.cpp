// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarks_reader.h"

#include "../model/bookmarks_store.h"

#include <QDir>
#include <QStandardPaths>

namespace QindaQt::Apps::FileManager::Public {

QVector<BookmarkEntry> readBookmarks(const QString &stateDirectory) {
  QVector<BookmarkEntry> entries;
  const BookmarksLoadResult loaded = BookmarksStore(stateDirectory).load();
  if (!loaded.ok()) {
    return entries;
  }
  for (const Bookmark &bookmark : loaded.bookmarks) {
    entries.append({bookmark.name, bookmark.path});
  }
  return entries;
}

QString bookmarksStateDirectory() {
  return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation))
      .filePath(QStringLiteral("qindaqt-file-manager"));
}

} // namespace QindaQt::Apps::FileManager::Public

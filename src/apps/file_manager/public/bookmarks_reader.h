// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QVector>

namespace QindaQt::Apps::FileManager::Public {

struct BookmarkEntry final {
  QString name;
  QString path; // absolute, cleaned directory path as stored by File Manager
};

// AGENT-CONTRACT: read-only view of File Manager's bookmark inventory for
// other modules (the portal file chooser, src/services/portal/choosers).
// File Manager owns the schema and the safety rules: this reader is a thin
// wrapper over model/bookmarks_store.cpp, so the 64 KiB cap, the 128-entry
// cap, symlink-refusing traversal, absolute/cleaned-path and name validation
// are the store's own and cannot drift. If the schema or location changes
// (ADR-0090), change it here in the same commit; consumers never open
// bookmarks-v1.json themselves. ADR-0450 records the boundary.
//
// Failure behavior: any failure (absent, oversized, malformed, unsafe root,
// one invalid entry) yields an empty list, never a partial one. Never
// writes. Reentrant; touches only the injected directory; blocking file I/O
// of at most 64 KiB, so call it from the GUI thread only for small reads.
[[nodiscard]] QVector<BookmarkEntry> readBookmarks(const QString &stateDirectory);

// The directory File Manager composes in main.cpp: GenericStateLocation +
// "qindaqt-file-manager". AGENT-GUARD: keep identical to
// fileManagerStateDirectory() in src/apps/file_manager/main.cpp.
[[nodiscard]] QString bookmarksStateDirectory();

} // namespace QindaQt::Apps::FileManager::Public

// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/themes/theme_directory_watcher.h>
#include <QDir>
#include <QFileInfo>
namespace QindaQt::Themes {
ThemeDirectoryWatcher::ThemeDirectoryWatcher(QStringList directories, QObject *parent)
    : QObject(parent) {
  directories.removeDuplicates();
  for (const auto &directory : directories.mid(0, 16))
    m_directories << QDir(directory).absolutePath();
  m_debounce.setSingleShot(true); m_debounce.setInterval(120);
  const auto changed = [this] { m_debounce.start(); };
  connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, changed);
  connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, changed);
  connect(&m_debounce, &QTimer::timeout, this, [this] { arm(); Q_EMIT definitionsChanged(); });
  arm();
}
void ThemeDirectoryWatcher::refresh() { m_debounce.start(); }
void ThemeDirectoryWatcher::arm() {
  QStringList wanted;
  for (const auto &directory : m_directories) {
    QString ancestor = directory;
    while (!QFileInfo(ancestor).isDir()) {
      const auto parent = QFileInfo(ancestor).dir().absolutePath();
      if (parent == ancestor) break;
      ancestor = parent;
    }
    if (QFileInfo(ancestor).isDir()) wanted << ancestor;
    if (ancestor != directory) continue;
    const auto files = QDir(directory).entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const auto &file : files.mid(0, 256)) wanted << QDir(directory).filePath(file);
  }
  wanted.removeDuplicates();
  const auto previous = m_watcher.files() + m_watcher.directories();
  QStringList removed, added;
  for (const auto &path : previous) if (!wanted.contains(path)) removed << path;
  for (const auto &path : wanted) if (!previous.contains(path)) added << path;
  if (!removed.isEmpty()) m_watcher.removePaths(removed);
  if (!added.isEmpty()) m_watcher.addPaths(added);
}
}

// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
namespace QindaQt::Themes {
// Event-driven definition invalidation only. Same-thread, owns its watches;
// consumers validate and atomically publish/retain their own catalog. Watches
// missing roots through their nearest existing parent, and reattaches after
// atomic renames. Bounded roots/files; no polling or rendering dependency.
class ThemeDirectoryWatcher final : public QObject {
  Q_OBJECT
public:
  explicit ThemeDirectoryWatcher(QStringList directories, QObject *parent = nullptr);
  void refresh();
Q_SIGNALS:
  void definitionsChanged();
private:
  void arm();
  QStringList m_directories;
  QFileSystemWatcher m_watcher;
  QTimer m_debounce;
};
}

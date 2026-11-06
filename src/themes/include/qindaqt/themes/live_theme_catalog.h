// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/themes/theme_spec.h>
#include <qindaqt/themes/theme_directory_watcher.h>
namespace QindaQt::Themes {
// Validated definitions, roots HIGH to LOW precedence. All objects stay on
// their GUI/owner thread. Reload publishes one complete bounded catalog;
// malformed edits retain its last good generation. Initial startup can skip a
// bad override to keep installed themes available, with an inspectable error.
class LiveThemeCatalog final : public QObject {
  Q_OBJECT
public:
  explicit LiveThemeCatalog(QStringList directories, QObject *parent = nullptr);
  const QVector<ThemeSpec> &themes() const { return m_themes; }
  QString error() const { return m_error; }
  bool reload();
Q_SIGNALS:
  void changed();
  void errorChanged();
private:
  QStringList m_directories;
  ThemeDirectoryWatcher m_watcher;
  QVector<ThemeSpec> m_themes;
  QString m_error;
};
}

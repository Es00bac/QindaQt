// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/themes/live_theme_catalog.h>
#include <qindaqt/themes/theme_loader.h>
#include <QDir>
#include <QFileInfo>
#include <QSet>
namespace QindaQt::Themes {
LiveThemeCatalog::LiveThemeCatalog(QStringList directories, QObject *parent)
    : QObject(parent), m_directories(directories.mid(0, 16)), m_watcher(m_directories) {
  connect(&m_watcher, &ThemeDirectoryWatcher::definitionsChanged, this, &LiveThemeCatalog::reload);
  reload();
}
bool LiveThemeCatalog::reload() {
  QVector<ThemeSpec> next; QSet<QString> ids; QStringList errors;
  int files = 0;
  for (const auto &directory : m_directories) {
    QSet<QString> directoryIds;
    const auto entries = QDir(directory).entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const auto &file : entries) {
      if (++files > 256) { errors << tr("The theme catalog exceeds 256 files."); break; }
      if (file.size() > 128 * 1024) { errors << tr("Theme file is larger than 128 KiB: %1").arg(file.fileName()); continue; }
      const auto loaded = ThemeLoader::fromFile(file.absoluteFilePath());
      if (!loaded.ok) { errors << loaded.error; continue; }
      if (directoryIds.contains(loaded.theme.id)) { errors << tr("Duplicate theme identifier in %1: %2").arg(directory, loaded.theme.id); continue; }
      directoryIds.insert(loaded.theme.id);
      if (!ids.contains(loaded.theme.id)) { ids.insert(loaded.theme.id); next << loaded.theme; }
    }
    if (files > 256) break;
  }
  if (next.isEmpty()) errors << tr("No valid theme definitions are available.");
  const auto error = errors.join(QLatin1Char('\n')).left(2048);
  if (m_error != error) { m_error = error; Q_EMIT errorChanged(); }
  if (next.isEmpty() || (!errors.isEmpty() && !m_themes.isEmpty())) return false;
  bool equal = next.size() == m_themes.size();
  if (equal) for (qsizetype i = 0; i < next.size(); ++i)
    if (next.at(i).toVariantMap() != m_themes.at(i).toVariantMap()) { equal = false; break; }
  if (!equal) { m_themes = std::move(next); Q_EMIT changed(); }
  return true;
}
}

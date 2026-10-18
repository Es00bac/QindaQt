// SPDX-License-Identifier: GPL-3.0-or-later
#include "saver_presentation.h"
#include <qindaqt/screensaver_runtime/saver_environment.h>
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
namespace QindaQt::LockGreeter {
SaverPresentation::SaverPresentation(Session::DesktopControls::ScreensaverPreferencesProvider &provider,
    Screensaver::SaverEnvironment *environment)
    : m_provider(provider), m_environment(environment) {
  connect(&provider, &Session::DesktopControls::ScreensaverPreferencesProvider::preferencesChanged,
          this, [this] { refresh(); });
  refresh();
}
void SaverPresentation::refresh() {
  const auto token = m_provider.currentPreferences().saver;
  QUrl scene;
  if (token == QStringLiteral("qinda-patrol")) scene = QUrl(QStringLiteral("qrc:/native-lock/PatrolScene.qml"));
  else if (token == QStringLiteral("circuit-reef")) scene = QUrl(QStringLiteral("qrc:/native-lock/ReefScene.qml"));
  Session::DesktopControls::ScreensaverCatalogEntry visual;
  if (m_environment) {
    // AGENT-GUARD: only the production root-managed catalog can supply lock
    // QML. Settings supplies an identifier, never a path or import directory.
    Session::DesktopControls::DesktopEntryScreensaverCatalog catalog;
    const auto installed = catalog.entry(token);
    if (installed && installed->showsOnLockScreen && !installed->qmlScene.isEmpty()) {
      visual = *installed; scene = installed->qmlScene;
    } else { visual.token = token; visual.qmlScene = scene; }
    m_environment->setEntry(visual);
  }
  if (scene == m_scene) return;
  m_scene = scene; Q_EMIT changed();
}
QObject *SaverPresentation::environment() const { return m_environment; }
}

// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/saver_environment.h>
#include <qindaqt/screensaver_runtime/saver_configuration.h>
#include <qindaqt/screensaver_runtime/frame_clock.h>
#include <qindaqt/screensaver_runtime/display_telemetry.h>
#include <qindaqt/screensaver_animation/score.h>
#include <qindaqt/platform/system_telemetry/system_telemetry.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/display_client/client.h>
#include <qindaqt/services/display_client/qt_display_transport.h>
#include <QDBusConnection>
#include <QQuickWindow>
#include <QQmlContext>
#include <QQuickView>

// A static library's resource must be referenced by a symbol that its consumer
// uses; otherwise the linker can discard the entire QML resource object.
static void initializeSaverResources() { Q_INIT_RESOURCE(saver_surface); }
namespace QindaQt::Screensaver {
class SaverEnvironment::Private {
public:
  Private() : transport(QDBusConnection::sessionBus()),
      settings(transport, SaverConfiguration::scopedKeys()), configuration(settings, false),
      displayTransport(QDBusConnection::sessionBus()), display(&displayTransport) {}
  Services::SettingsClient::QtSettingsTransport transport;
  Services::SettingsClient::SettingsClient settings;
  SaverConfiguration configuration;
  Platform::Telemetry::SystemTelemetry telemetry;
  FrameClock clock;
  DisplayClient::QtDisplayTransport displayTransport;
  DisplayClient::Client display;
  Session::DesktopControls::ScreensaverCatalogEntry entry;
};
SaverEnvironment::SaverEnvironment(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {
  initializeSaverResources();
  Animation::registerTypes();
  connect(&d->configuration, &SaverConfiguration::changed, this, &SaverEnvironment::reconcile);
  QString error;
  if (!d->settings.start(&error)) qWarning("screensaver settings unavailable: %s", qPrintable(error));
  d->display.start();
}
SaverEnvironment::~SaverEnvironment() { d->telemetry.stop(); d->settings.stop(); d->display.stop(); }
void SaverEnvironment::setEntry(const Session::DesktopControls::ScreensaverCatalogEntry &entry) {
  d->entry = entry; d->configuration.setEntry(entry); reconcile(); Q_EMIT changed();
}
void SaverEnvironment::reconcile() {
  const bool visibleScene = !d->entry.qmlScene.isEmpty();
  if (visibleScene && d->entry.telemetryRequired) d->telemetry.start(); else d->telemetry.stop();
  const auto quality = d->configuration.values().value("quality", "balanced").toString();
  const int fps = quality == QLatin1String("smooth") ? 60 : quality == QLatin1String("quiet") ? 24 : 30;
  d->clock.configure(visibleScene && !d->configuration.reducedMotion(), fps);
}
void SaverEnvironment::attach(QQuickWindow &window) {
  connect(&window, &QQuickWindow::frameSwapped, &d->clock, &FrameClock::framePresented);
  auto *display = new DisplayTelemetry(window, &d->display);
  if (auto *view = qobject_cast<QQuickView *>(&window))
    view->rootContext()->setContextProperty(QStringLiteral("saverDisplay"), display);
}
QObject *SaverEnvironment::configuration() const { return &d->configuration; }
QObject *SaverEnvironment::telemetry() const { return &d->telemetry; }
QObject *SaverEnvironment::clock() const { return &d->clock; }
QUrl SaverEnvironment::scene() const { return d->entry.qmlScene; }
QString SaverEnvironment::title() const { return d->entry.name; }
bool SaverEnvironment::telemetryRequired() const { return d->entry.telemetryRequired; }
}

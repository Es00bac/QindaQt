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
#include <qindaqt/services/power_client/power_client.h>
#include <qindaqt/services/power_client/qt_power_transport.h>
#include "frame_cadence_p.h"
#include "battery_projection_p.h"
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
      displayTransport(QDBusConnection::sessionBus()), display(&displayTransport),
      powerTransport(QDBusConnection::sessionBus()),power(&powerTransport) {}
  Services::SettingsClient::QtSettingsTransport transport;
  Services::SettingsClient::SettingsClient settings;
  SaverConfiguration configuration;
  Platform::Telemetry::SystemTelemetry telemetry{{QStringLiteral("/proc"),QStringLiteral("/sys"),false}};
  FrameClock clock;
  DisplayClient::QtDisplayTransport displayTransport;
  DisplayClient::Client display;
  Power::QtPowerTransport powerTransport;
  Power::PowerClient power;
  Session::DesktopControls::ScreensaverCatalogEntry entry;
};
SaverEnvironment::SaverEnvironment(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {
  initializeSaverResources();
  Animation::registerTypes();
  connect(&d->configuration, &SaverConfiguration::changed, this, &SaverEnvironment::reconcile);
  const auto publish=[this] { updateCadence(); Q_EMIT readingsChanged(); };
  connect(&d->power,&Power::PowerClient::snapshotChanged,this,publish);
  connect(&d->power,&Power::PowerClient::stateChanged,this,publish);
  connect(&d->telemetry,&Platform::Telemetry::SystemTelemetry::changed,this,publish);
  QString error;
  if (!d->settings.start(&error)) qWarning("screensaver settings unavailable: %s", qPrintable(error));
  d->display.start();
}
SaverEnvironment::~SaverEnvironment() {
  // Retiring a reader can emit changed. Teardown must never reconcile those
  // notifications into a new sampler/clock while its collaborators disappear.
  disconnect(&d->configuration,nullptr,this,nullptr);
  disconnect(&d->telemetry,nullptr,this,nullptr);
  disconnect(&d->power,nullptr,this,nullptr);
  d->clock.configure(false,30);
  d->telemetry.stop(); d->settings.stop(); d->display.stop(); d->power.stop();
}
void SaverEnvironment::setEntry(const Session::DesktopControls::ScreensaverCatalogEntry &entry) {
  d->entry = entry; d->configuration.setEntry(entry); reconcile(); Q_EMIT changed();
}
void SaverEnvironment::reconcile() {
  const bool visibleScene = !d->entry.qmlScene.isEmpty();
  if (visibleScene && d->entry.telemetryRequired) d->telemetry.start(); else d->telemetry.stop();
  const bool followPower=visibleScene && !d->configuration.reducedMotion()
      && d->configuration.values().value("quality").toString()=="automatic";
  const bool readPower=followPower || (visibleScene && d->entry.telemetryRequired);
  if (readPower && d->power.state()==Power::PowerClientState::Stopped) d->power.start();
  else if (!readPower && d->power.state()!=Power::PowerClientState::Stopped) d->power.stop();
  updateCadence();
}
void SaverEnvironment::updateCadence() {
  const auto quality=d->configuration.values().value("quality","balanced").toString();
  const bool current=d->power.state()==Power::PowerClientState::Ready && d->power.hasSnapshot();
  const auto power=current ? d->power.snapshot() : Power::Snapshot{};
  const auto battery=readings().value("batteryState").toString();
  const int fps=Detail::frameCadence(quality,current ? &power : nullptr,battery,d->telemetry.fresh());
  // A snapshot updates only the cap. Never restart the sampler or reset acting
  // time on a battery/profile edge; FrameClock preserves time while active.
  d->clock.configure(!d->entry.qmlScene.isEmpty() && !d->configuration.reducedMotion(),fps);
}
void SaverEnvironment::attach(QQuickWindow &window) {
  connect(&window, &QQuickWindow::frameSwapped, &d->clock, &FrameClock::framePresented);
  auto *display = new DisplayTelemetry(window, &d->display);
  if (auto *view = qobject_cast<QQuickView *>(&window))
    view->rootContext()->setContextProperty(QStringLiteral("saverDisplay"), display);
}
QObject *SaverEnvironment::configuration() const { return &d->configuration; }
QObject *SaverEnvironment::telemetry() const { return &d->telemetry; }
QVariantMap SaverEnvironment::readings() const {
  const bool current=d->power.state()==Power::PowerClientState::Ready && d->power.hasSnapshot();
  const auto power=current ? d->power.snapshot() : Power::Snapshot{};
  return Detail::projectPowerBattery(d->telemetry.readings(),current ? &power : nullptr);
}
QObject *SaverEnvironment::clock() const { return &d->clock; }
QUrl SaverEnvironment::scene() const { return d->entry.qmlScene; }
QString SaverEnvironment::title() const { return d->entry.name; }
bool SaverEnvironment::telemetryRequired() const { return d->entry.telemetryRequired; }
}

// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../support/settings_client_fixture.h"
#include <qindaqt/screensaver_runtime/display_telemetry.h>
#include <qindaqt/screensaver_runtime/frame_clock.h>
#include <qindaqt/screensaver_runtime/saver_configuration.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QtTest>
#include <limits>
using namespace QindaQt;
using namespace Screensaver;
using namespace Tests;
using namespace Services::SettingsClient;
namespace {
QVariantMap values(const QString &options) {
  return {{"power.screensaverOptions", options}, {"accessibility.reducedMotion", false}, {"accessibility.reducedTransparency", false}};
}
Session::DesktopControls::ScreensaverCatalogEntry entry() {
  Session::DesktopControls::ScreensaverCatalogEntry result; result.token = "example"; result.telemetryRequired = true;
  result.configuration = {QVariantMap{{"key", "rain"}, {"label", "Rain"}, {"type", "boolean"}, {"default", true}},
      QVariantMap{{"key", "rate"}, {"label", "Rate"}, {"type", "integer"}, {"minimum", 10}, {"maximum", 60}, {"default", 30}}};
  return result;
}
}
class SaverRuntimeTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void physicalModeIsIndependentFromRoundedRenderDpr() {
    Display::Snapshot snapshot;
    Display::Output output; output.connectorName = "eDP-1"; output.enabled = true;
    output.logicalSize = {1536,864}; output.scale = 1.25; output.modeId = "native";
    output.modes = {{"native", {1920,1080}, 60000, true}};
    snapshot.outputs = {output};
    const auto mode = DisplayTelemetry::modeReadings(snapshot, "eDP-1");
    QCOMPARE(mode.value("width").toInt(), 1920); QCOMPARE(mode.value("height").toInt(), 1080);
    QCOMPARE(mode.value("scale").toDouble(), 1.25); QCOMPARE(mode.value("refreshHertz").toDouble(), 60.0);
    QVERIFY(DisplayTelemetry::modeReadings(snapshot, "HDMI-A-1").isEmpty());
    snapshot.outputs.append(output); QVERIFY(DisplayTelemetry::modeReadings(snapshot, "eDP-1").isEmpty());
    snapshot.outputs.removeLast(); snapshot.outputs[0].modeId = "missing";
    QVERIFY(DisplayTelemetry::modeReadings(snapshot, "eDP-1").isEmpty());
    snapshot.outputs[0] = output; snapshot.outputs[0].enabled = false;
    QVERIFY(DisplayTelemetry::modeReadings(snapshot, "eDP-1").isEmpty());
  }
  void bufferUsesTheActualWindowAndFractionalScale() {
    const auto buffer = DisplayTelemetry::bufferReadings({1280,720}, 1.25);
    QCOMPARE(buffer.value("bufferWidth").toInt(), 1600); QCOMPARE(buffer.value("bufferHeight").toInt(), 900);
    QCOMPARE(buffer.value("renderScale").toDouble(), 1.25);
    QVERIFY(DisplayTelemetry::bufferReadings({}, 1.25).isEmpty());
    QVERIFY(DisplayTelemetry::bufferReadings({1280,720}, 0).isEmpty());
    QVERIFY(DisplayTelemetry::bufferReadings({1280,720}, std::numeric_limits<double>::infinity()).isEmpty());
  }
  void clockWaitsForRealFramesAndCoalesces() {
    FrameClock clock; QSignalSpy ticks(&clock, &FrameClock::advanced);
    clock.configure(true, 30); QCOMPARE(ticks.size(), 1);
    QTest::qWait(80); QCOMPARE(ticks.size(), 1);
    for (int i=0;i<10;++i) clock.framePresented();
    QTRY_COMPARE(ticks.size(), 2);
    QTest::qWait(80); QCOMPARE(ticks.size(), 2);
    clock.configure(false, 30); clock.framePresented();
    QTest::qWait(60); QCOMPARE(ticks.size(), 2);
  }
  void normalizesOptionsAndConfirmsWithoutLosingOtherSavers() {
    FakeSettingsTransport transport;
    SettingsClient client(transport, SaverConfiguration::scopedKeys(), {.requestTimeoutMilliseconds=200, .debounceMilliseconds=0, .retryMilliseconds={10}});
    SaverConfiguration config(client, true); config.setEntry(entry());
    QVERIFY(config.reducedMotion()); QVERIFY(!config.setValue("rain", false));
    QVERIFY(client.start()); Q_EMIT transport.ownerChanged(":1.20");
    QTRY_COMPARE(transport.snapshots.size(), 1); auto request = transport.snapshots.takeFirst();
    const QString stored = "{\"example\":{\"rain\":false,\"rate\":999},\"other\":{\"keep\":true}}";
    Q_EMIT transport.snapshotReceived(request.token, request.owner, fakeSnapshotWire(0, values(stored)));
    QTRY_VERIFY(config.available()); QVERIFY(!config.reducedMotion());
    QCOMPARE(config.values().value("rain"), false); QCOMPARE(config.values().value("rate"), 30);
    QVERIFY(!config.setValue("command", "bad")); QVERIFY(!config.setValue("rate", 30.5));
    QVERIFY(config.setValue("rate", 24)); QTRY_COMPARE(transport.commits.size(), 1);
    const auto write = transport.commits.takeFirst();
    const auto json = write.operations.first().toMap().value("value").toString();
    QVERIFY(json.contains("\"other\"")); QVERIFY(json.contains("\"rate\":24"));
    Q_EMIT transport.commitReceived(write.token, write.owner, fakeCommitWire(Services::SettingsProtocol::SettingsWireStatus::Applied, 0, 1, {{"power.screensaverOptions",json}}));
    QVERIFY(config.busy()); QTRY_COMPARE(transport.snapshots.size(), 1); request = transport.snapshots.takeFirst();
    Q_EMIT transport.snapshotReceived(request.token, request.owner, fakeSnapshotWire(1, values(json)));
    QTRY_VERIFY(!config.busy()); QCOMPARE(config.values().value("rate").toInt(), 24);
    SaverConfiguration visual(client, false); visual.setEntry(entry());
    QVERIFY(!visual.setValue("rain", true)); QVERIFY(!visual.restoreDefaults());
  }
};
QTEST_GUILESS_MAIN(SaverRuntimeTests)
#include "tst_saver_runtime.moc"

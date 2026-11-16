// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../support/settings_client_fixture.h"
#include <qindaqt/screensaver_runtime/display_telemetry.h>
#include <qindaqt/screensaver_runtime/frame_clock.h>
#include <qindaqt/screensaver_runtime/saver_configuration.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QtTest>
#include <limits>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QFile>
#include <QTemporaryDir>
#include <QJSValue>
using namespace QindaQt;
using namespace Screensaver;
using namespace Tests;
using namespace Services::SettingsClient;
static void initializeSurfaceResources() { Q_INIT_RESOURCE(saver_surface); }
namespace {
QVariantMap values(const QString &options) {
  return {{"power.screensaverOptions", options}, {"accessibility.reducedMotion", false}, {"accessibility.reducedTransparency", false},
          {"fonts.pointSize", 10.0}, {"accessibility.textScale", 1.0}};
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
  void readOnlySceneProjectionRetainsMandatoryFallback() {
    initializeSurfaceResources(); QTemporaryDir directory; QVERIFY(directory.isValid());
    QFile sceneFile(directory.filePath("Scene.qml")); QVERIFY(sceneFile.open(QIODevice::WriteOnly));
    sceneFile.write("import QtQuick\nItem { objectName: \"projection.scene\"; property var telemetryReadings: ({}); property var displayReadings: ({}); property bool telemetryFresh: false; property real telemetryAgeMilliseconds: -1; property bool telemetryEmbedded: true }\n"); sceneFile.close();
    QQuickView view; QStringList warnings;
    connect(view.engine(),&QQmlEngine::warnings,this,[&](const QList<QQmlError> &errors) {
      for (const auto &error:errors) warnings.append(error.toString());
    });
    const QVariantMap display{{"width",1920},{"height",1080},{"bufferWidth",1600},{"bufferHeight",900}};
    view.engine()->rootContext()->setContextProperty("saverDisplay",QVariantMap{{"readings",display}});
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(1280,720);
    view.setSource(QUrl("qrc:/qindaqt/savers/SaverSurface.qml"));
    QVERIFY2(view.status()==QQuickView::Ready,qPrintable(warnings.join('\n')));
    auto *root=view.rootObject(); QVERIFY(root);
    QVariantMap environment{{"scene",QUrl::fromLocalFile(sceneFile.fileName())},{"title","Fixture"},{"telemetryRequired",true},
        {"configuration",QVariantMap{{"values",QVariantMap{}},{"reducedMotion",false}}},
        {"clock",QVariantMap{{"seconds",3.0}}},
        {"telemetry",QVariantMap{{"readings",QVariantMap{{"cpuUsagePercent",37.0}}},{"fresh",true},{"sampleAgeMilliseconds",1250.0}}}};
    root->setProperty("environment",environment); view.show();
    QQuickItem *scene=nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((scene=root->findChild<QQuickItem *>("projection.scene")),3000);
    QTRY_VERIFY(root->property("sceneTelemetry").toBool());
    const auto projected=[](const QVariant &value) {
      return value.metaType()==QMetaType::fromType<QJSValue>() ? value.value<QJSValue>().toVariant().toMap() : value.toMap();
    };
    QCOMPARE(projected(scene->property("telemetryReadings")).value("cpuUsagePercent").toDouble(),37.0);
    QCOMPARE(projected(scene->property("displayReadings")).value("width").toInt(),1920);
    QCOMPARE(projected(scene->property("displayReadings")).value("bufferWidth").toInt(),1600);
    QVERIFY(scene->property("telemetryFresh").toBool());
    QCOMPARE(scene->property("telemetryAgeMilliseconds").toDouble(),1250.0);
    auto *fallback=root->findChild<QQuickItem *>("telemetry.fallback"); QVERIFY(fallback); QVERIFY(!fallback->isVisible());
    environment["telemetry"]=QVariantMap{{"readings",QVariantMap{{"cpuUsagePercent",59.0}}},{"fresh",false},{"sampleAgeMilliseconds",4500.0}};
    root->setProperty("environment",environment);
    QTRY_COMPARE(projected(scene->property("telemetryReadings")).value("cpuUsagePercent").toDouble(),59.0);
    QVERIFY(!scene->property("telemetryFresh").toBool());
    scene->setProperty("telemetryEmbedded",false); QTRY_VERIFY(fallback->isVisible());
    QCOMPARE(projected(fallback->property("readings")).value("cpuUsagePercent").toDouble(),59.0);
    QVERIFY(!fallback->property("fresh").toBool());
    QCOMPARE(fallback->property("sampleAgeMilliseconds").toDouble(),4500.0);
    QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
  }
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
    const auto before=clock.seconds();
    clock.configure(true,60); QCOMPARE(ticks.size(),2); QCOMPARE(clock.seconds(),before);
    clock.configure(true,24); QCOMPARE(ticks.size(),2); QCOMPARE(clock.seconds(),before);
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
QTEST_MAIN(SaverRuntimeTests)
#include "tst_saver_runtime.moc"

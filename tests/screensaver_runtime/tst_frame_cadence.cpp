// SPDX-License-Identifier: LGPL-3.0-or-later
#include "frame_cadence_p.h"
#include "battery_projection_p.h"
#include <QtTest>
using QindaQt::Screensaver::Detail::frameCadence;
using namespace QindaQt::Power;
class FrameCadenceTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void batteryProjectionRetiresOldOwnersAndUnknownFields() {
    using QindaQt::Screensaver::Detail::projectPowerBattery;
    const QVariantMap raw{{"cpuUsagePercent",37.0},{"batteryPercent",99.0},{"batteryState","Full"}};
    auto result=projectPowerBattery(raw,nullptr);
    QVERIFY(!result.contains("batteryPercent")); QVERIFY(!result.contains("batteryState"));
    QCOMPARE(result.value("cpuUsagePercent").toDouble(),37.0);
    Snapshot power; power.availability=Availability::Degraded; power.capabilities=Capability::Supplies;
    power.composite.present=true; power.composite.percentageKnown=true; power.composite.percentage=54;
    power.composite.state=ChargeState::Discharging; power.composite.netRateKnown=true; power.composite.netRateWatts=-12;
    result=projectPowerBattery(raw,&power);
    QCOMPARE(result.value("batteryPercent").toDouble(),54.0);
    QCOMPARE(result.value("batteryPowerWatts").toDouble(),12.0);
    QCOMPARE(result.value("batteryState").toString(),QStringLiteral("Discharging"));
    power.composite.percentageKnown=false; power.composite.state=ChargeState::Unknown;
    result=projectPowerBattery(raw,&power);
    QVERIFY(!result.contains("batteryPercent")); QVERIFY(!result.contains("batteryState"));
    power.wireValid=false; QVERIFY(!projectPowerBattery(raw,&power).contains("batteryPowerWatts"));
    power.wireValid=true; power.capabilities={}; QVERIFY(!projectPowerBattery(raw,&power).contains("batteryPowerWatts"));
  }
  void manualChoicesRemainExplicit() {
    Snapshot power; power.availability=Availability::Ready; power.capabilities=Capability::Profiles;
    power.profiles.activeProfileId="power-saver"; power.source.onBattery=true;
    QCOMPARE(frameCadence(u"smooth",&power,u"Discharging",true),60);
    QCOMPARE(frameCadence(u"balanced",&power,u"Discharging",true),30);
    QCOMPARE(frameCadence(u"quiet",nullptr,u"Full",true),24);
    QCOMPARE(frameCadence(u"unknown",nullptr,u"Full",true),30);
  }
  void automaticUsesOnlyCurrentPowerTruthOrFreshFallback() {
    Snapshot power; power.availability=Availability::Ready; power.capabilities=Capability::Profiles;
    power.profiles.activeProfileId="power-saver"; power.source.acPresent=true;
    QCOMPARE(frameCadence(u"automatic",&power,u"Full",true),24);
    power.profiles.activeProfileId="balanced";
    QCOMPARE(frameCadence(u"automatic",&power,u"Discharging",true),30);
    power.profiles.activeProfileId="performance";
    QCOMPARE(frameCadence(u"automatic",&power,u"Discharging",true),60);
    power.capabilities={}; power.source.onBattery=true;
    QCOMPARE(frameCadence(u"automatic",&power,u"Full",true),24);
    power.source.onBattery=false;
    QCOMPARE(frameCadence(u"automatic",&power,u"Discharging",true),60);
    power.wireValid=false;
    QCOMPARE(frameCadence(u"automatic",&power,u"Discharging",true),24);
    power.wireValid=true; power.availability=Availability::Degraded;
    QCOMPARE(frameCadence(u"automatic",&power,u"Full",true),60);
    QCOMPARE(frameCadence(u"automatic",nullptr,u"Full",false),30);
    QCOMPARE(frameCadence(u"automatic",nullptr,u"Discharging",false),30);
    QCOMPARE(frameCadence(u"automatic",nullptr,u"Charging",true),60);
    QCOMPARE(frameCadence(u"automatic",nullptr,u"Unknown",true),30);
  }
};
QTEST_GUILESS_MAIN(FrameCadenceTests)
#include "tst_frame_cadence.moc"

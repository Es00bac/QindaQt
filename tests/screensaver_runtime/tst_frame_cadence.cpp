// SPDX-License-Identifier: LGPL-3.0-or-later
#include "frame_cadence_p.h"
#include <QtTest>
using QindaQt::Screensaver::Detail::frameCadence;
using namespace QindaQt::Power;
class FrameCadenceTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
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

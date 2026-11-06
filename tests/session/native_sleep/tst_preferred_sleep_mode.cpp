// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../support/settings_client_fixture.h"
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QtTest>
using namespace QindaQt;
using namespace Session::NativeSleep;
using namespace Services::SettingsClient;
using namespace Tests;
class PreferredSleepModeTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void followsSourceAndFencesUnknownAuthority() {
    FakeSettingsTransport transport;
    SettingsClient settings(transport, PreferredSleepMode::scopedKeys(),
        {.requestTimeoutMilliseconds=200,.debounceMilliseconds=0,.retryMilliseconds={10}});
    std::optional<SleepSource> source = SleepSource{"battery", ":1.30", 7};
    PreferredSleepMode mode(settings, [&] { return source; });
    QVERIFY(!mode.mode()); QVERIFY(mode.stamp().isEmpty()); QVERIFY(settings.start());
    Q_EMIT transport.ownerChanged(":1.20"); QTRY_COMPARE(transport.snapshots.size(), 1);
    const auto request = transport.snapshots.takeFirst();
    Q_EMIT transport.snapshotReceived(request.token, request.owner, fakeSnapshotWire(0,
        {{"power.sleep.ac.mode", "suspend"}, {"power.sleep.battery.mode", "suspend-then-hibernate"},
         {"power.sleep.lowBattery.mode", "hibernate"}}));
    QTRY_COMPARE(mode.mode(), std::optional(SleepMode::SuspendThenHibernate));
    const auto batteryStamp = mode.stamp();
    source->name = "ac"; mode.refreshSource(); QCOMPARE(mode.mode(), std::optional(SleepMode::Suspend));
    QVERIFY(mode.stamp() != batteryStamp);
    source->name = "lowBattery"; mode.refreshSource(); QCOMPARE(mode.mode(), std::optional(SleepMode::Hibernate));
    source.reset(); mode.refreshSource(); QVERIFY(!mode.mode()); QVERIFY(mode.stamp().isEmpty());
    source = SleepSource{"battery", ":1.30", 8}; mode.refreshSource();
    QCOMPARE(mode.mode(), std::optional(SleepMode::SuspendThenHibernate)); QVERIFY(mode.stamp() != batteryStamp);
    Q_EMIT transport.ownerChanged(":1.21"); QVERIFY(!mode.mode());
    // A reply from the retired provider cannot restore a selected mode.
    Q_EMIT transport.snapshotReceived(request.token, request.owner, fakeSnapshotWire(0,
        {{"power.sleep.ac.mode", "suspend"}, {"power.sleep.battery.mode", "hibernate"}, {"power.sleep.lowBattery.mode", "hibernate"}}));
    QVERIFY(!mode.mode());
  }
  void tokensAreClosedAndRoundTrip() {
    for (const auto mode : {SleepMode::Suspend, SleepMode::Hibernate, SleepMode::HybridSleep, SleepMode::SuspendThenHibernate})
      QCOMPARE(tokenMode(modeToken(mode)), std::optional(mode));
    QVERIFY(!tokenMode("command")); QVERIFY(!tokenMode(""));
  }
};
QTEST_GUILESS_MAIN(PreferredSleepModeTests)
#include "tst_preferred_sleep_mode.moc"

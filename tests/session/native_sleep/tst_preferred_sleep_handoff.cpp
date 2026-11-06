// SPDX-License-Identifier: GPL-3.0-or-later
#include "sleep_test_support.h"
#include "../../support/settings_client_fixture.h"
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
using namespace SleepTest;
namespace {
QDBusMessage preferredCall() {
  return QDBusMessage::createMethodCall(QStringLiteral("org.qindaqt.Sleep1"),
      QStringLiteral("/org/qindaqt/Sleep1"), QStringLiteral("org.qindaqt.Sleep1"), QStringLiteral("Sleep"));
}
struct ModeSettings {
  Tests::FakeSettingsTransport transport;
  Services::SettingsClient::SettingsClient settings{transport, PreferredSleepMode::scopedKeys(),
      {.requestTimeoutMilliseconds=200,.debounceMilliseconds=0,.retryMilliseconds={10}}};
  SleepSource source{"battery", ":1.30", 7};
  PreferredSleepMode mode{settings, [this] { return std::optional(source); }};
  void start() {
    QVERIFY(settings.start()); Q_EMIT transport.ownerChanged(":1.20");
    QTRY_COMPARE(transport.snapshots.size(), 1); const auto request = transport.snapshots.takeFirst();
    Q_EMIT transport.snapshotReceived(request.token, request.owner, Tests::fakeSnapshotWire(0,
        {{"power.sleep.ac.mode", "suspend"}, {"power.sleep.battery.mode", "suspend-then-hibernate"},
         {"power.sleep.lowBattery.mode", "hibernate"}}));
    QTRY_VERIFY(mode.mode().has_value());
  }
};
}
class PreferredSleepHandoffTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void selectedBatteryModeStillRequiresProtection() {
    Fixture f; f.start(); f.service.stop(); ModeSettings settings; settings.start();
    SleepService service(f.supervisor, f.coordinator, settings.mode, quint32(::getuid())); QVERIFY(service.start());
    const auto pending = f.attacker.asyncCall(preferredCall(), 5000);
    QTRY_COMPARE(f.native.requests, 1); QVERIFY(f.logind.actionMethods.isEmpty());
    f.native.state(true, true); QTRY_VERIFY(f.monitor.presentationProtected());
    const auto reply = waitReply(pending); QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(reply.signature(), QStringLiteral("b")); QVERIFY(reply.arguments().first().toBool());
    QCOMPARE(f.logind.actionMethods, QStringList{QStringLiteral("SuspendThenHibernate")});
  }
  void changedSourceRetiresThePendingPreferredMode() {
    Fixture f; f.start(); f.service.stop(); ModeSettings settings; settings.start();
    SleepService service(f.supervisor, f.coordinator, settings.mode, quint32(::getuid())); QVERIFY(service.start());
    const auto pending = f.attacker.asyncCall(preferredCall(), 5000); QTRY_COMPARE(f.native.requests, 1);
    settings.source.name = "ac"; settings.mode.refreshSource();
    const auto refused = waitReply(pending); QCOMPARE(refused.type(), QDBusMessage::ReplyMessage);
    QVERIFY(!refused.arguments().first().toBool()); QVERIFY(f.logind.actionMethods.isEmpty());
    f.native.state(true, true); QTRY_VERIFY(f.monitor.presentationProtected());
    const auto current = waitReply(f.attacker.asyncCall(preferredCall(), 5000));
    QCOMPARE(current.type(), QDBusMessage::ReplyMessage); QVERIFY(current.arguments().first().toBool());
    QCOMPARE(f.logind.actionMethods, QStringList{QStringLiteral("Suspend")});
  }
};
QTEST_GUILESS_MAIN(PreferredSleepHandoffTests)
#include "tst_preferred_sleep_handoff.moc"

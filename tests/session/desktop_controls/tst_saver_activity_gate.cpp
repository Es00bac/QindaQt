// SPDX-License-Identifier: GPL-3.0-or-later
#include "saver_activity_gate.h"
#include "../../services/native_lock_service/private_bus.h"
#include "../../apps/settings/power/power_settings_test_support.h"
#include <QDBusVirtualObject>
#include <QtTest>
using namespace QindaQt;
using namespace Session::DesktopControls;
using namespace Apps::SettingsPower::TestSupport;
namespace {
class SaverWire final : public QDBusVirtualObject {
public:
  explicit SaverWire(QDBusConnection connection) : bus(std::move(connection)) {}
  QString introspect(const QString &) const override { return {}; }
  bool handleMessage(const QDBusMessage &message, const QDBusConnection &) override {
    if (message.interface() != "org.freedesktop.ScreenSaver" || message.member() != "GetActive") return false;
    ++queries;
    if (defer) held = message; else bus.send(message.createReply(active));
    return true;
  }
  void claim() {
    QVERIFY(bus.registerVirtualObject("/ScreenSaver", this));
    QVERIFY(bus.registerService("org.qindaqt.Session1"));
    QVERIFY(bus.registerService("org.freedesktop.ScreenSaver"));
  }
  void edge(bool value, const QDBusConnection *sender = nullptr) {
    active = value;
    auto message = QDBusMessage::createSignal("/ScreenSaver", "org.freedesktop.ScreenSaver", "ActiveChanged");
    message.setArguments({value}); (sender ? *sender : bus).send(message);
  }
  QDBusConnection bus;
  bool active = false, defer = false;
  int queries = 0;
  QDBusMessage held;
};
struct Fixture {
  PrivateBus broker;
  QDBusConnection actor = broker.connect("actor"), client = broker.connect("client"), attacker = broker.connect("attacker");
  SaverWire wire{actor};
  FakePowerTransport transport;
  Power::PowerClient power{&transport};
  SaverActivityGate gate{client, power};
  void start(bool delayed = false) {
    QVERIFY(!broker.address.isEmpty()); wire.defer = delayed; wire.claim();
    publish(power, transport, readySnapshot());
    Q_EMIT transport.idleInhibitorsChanged(":1.80", 7, 0);
    gate.start();
  }
};
}
class SaverGateTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void sharedLeasesAndSleepWithdrawPlaybackWithoutPolling() {
    Fixture f; f.start(); QTRY_VERIFY(f.gate.allowsPlayback());
    const int queries = f.wire.queries; QTest::qWait(350); QCOMPARE(f.wire.queries, queries);
    Q_EMIT f.transport.idleInhibitorsChanged(":1.80", 7, 7); QVERIFY(!f.gate.allowsPlayback());
    Q_EMIT f.transport.idleInhibitorsChanged(":1.80", 7, 0); QVERIFY(f.gate.allowsPlayback());
    auto snapshot = readySnapshot(41, 8); snapshot.source.preparingForSleep = true;
    Q_EMIT f.transport.invalidated(":1.80", 41, 8);
    const auto readback = f.transport.fetches.last(); f.transport.finishSnapshot(readback.first, readback.second, snapshot);
    QVERIFY(!f.gate.allowsPlayback());
    f.transport.announceOwner(QString{}); QVERIFY(!f.gate.allowsPlayback());
  }
  void activeEdgeRetiresOldInactiveReplyAndForeignSignalsCannotUnlock() {
    Fixture f; f.start(true); QTRY_COMPARE(f.wire.queries, 1);
    const auto old = f.wire.held;
    f.wire.edge(true); QTest::qWait(40);
    f.actor.send(old.createReply(false)); QTest::qWait(60); QVERIFY(!f.gate.allowsPlayback());
    f.wire.edge(false, &f.attacker); QTest::qWait(60); QVERIFY(!f.gate.allowsPlayback());
    QCOMPARE(f.wire.queries, 1);
    f.wire.defer = false; f.wire.edge(false); QTRY_VERIFY(f.gate.allowsPlayback());
    f.wire.edge(true); QTRY_VERIFY(!f.gate.allowsPlayback());
  }
  void ownerQuorumLossAndLateReplyCannotReviveOldSession() {
    Fixture f; f.start(true); QTRY_COMPARE(f.wire.queries, 1); const auto old = f.wire.held;
    QVERIFY(f.actor.unregisterService("org.qindaqt.Session1"));
    QTest::qWait(80); f.actor.send(old.createReply(false)); QTest::qWait(60);
    QVERIFY(!f.gate.allowsPlayback());
    QVERIFY(f.attacker.registerService("org.qindaqt.Session1")); QTest::qWait(80);
    QVERIFY(!f.gate.allowsPlayback());
    QVERIFY(f.attacker.unregisterService("org.qindaqt.Session1"));
    f.wire.defer = false; QVERIFY(f.actor.registerService("org.qindaqt.Session1"));
    QTRY_VERIFY(f.gate.allowsPlayback());
    f.gate.stop(); QVERIFY(!f.gate.allowsPlayback());
  }
};
QTEST_GUILESS_MAIN(SaverGateTests)
#include "tst_saver_activity_gate.moc"

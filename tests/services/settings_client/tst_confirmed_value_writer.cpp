// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../support/settings_client_fixture.h"
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/settings_client/confirmed_value_writer.h>
#include <QtTest>
using namespace QindaQt::Tests;
using namespace QindaQt::Services::SettingsClient;
using QindaQt::Services::SettingsProtocol::SettingsWireStatus;
namespace {
const QString Key = QStringLiteral("power.screensaverOptions");
struct Fixture {
  QString initialValue = QStringLiteral("old");
  FakeSettingsTransport transport;
  SettingsClient client{transport, {Key}, {.requestTimeoutMilliseconds=200, .debounceMilliseconds=0, .retryMilliseconds={10}}};
  ConfirmedValueWriter writer{client};
  void snapshot(quint64 revision, const QString &value) {
    const auto request = transport.snapshots.takeFirst();
    Q_EMIT transport.snapshotReceived(request.token, request.owner, fakeSnapshotWire(revision, {{Key, value}}));
  }
  void applied() {
    const auto request = transport.commits.takeFirst();
    Q_EMIT transport.commitReceived(request.token, request.owner, fakeCommitWire(SettingsWireStatus::Applied, 1, 2, {{Key, "new"}}));
  }
};
}
#define READY(f) QVERIFY(f.client.start()); Q_EMIT f.transport.ownerChanged(":1.20"); \
  QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(1, f.initialValue); QTRY_COMPARE(f.client.state(), ClientState::Ready)
class ConfirmedValueWriterTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void appliedIsNotReadback() {
    Fixture f; READY(f);
    QVERIFY(f.writer.write(Key, "new")); QVERIFY(f.writer.busy());
    QTRY_COMPARE(f.transport.commits.size(), 1); f.applied();
    QVERIFY(f.writer.busy()); QVERIFY(!f.writer.confirmed());
    QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(2, "new");
    QTRY_VERIFY(f.writer.confirmed()); QVERIFY(!f.writer.busy()); QVERIFY(f.writer.error().isEmpty());
  }
  void staleMatchingValueCannotConfirmNewRevision() {
    // Same value at the old revision is valid stale authority. A same-revision
    // *changed* value would instead be correctly rejected by SettingsClient.
    Fixture f; f.initialValue = "new"; READY(f);
    QVERIFY(f.writer.write(Key, "new")); QTRY_COMPARE(f.transport.commits.size(), 1); f.applied();
    QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(1, "new");
    QVERIFY(f.writer.busy()); QVERIFY(!f.writer.confirmed());
    f.client.refresh(); QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(2, "new");
    QTRY_VERIFY(f.writer.confirmed());
  }
  void freshDifferentValueReportsConflict() {
    Fixture f; READY(f);
    QVERIFY(f.writer.write(Key, "new")); QTRY_COMPARE(f.transport.commits.size(), 1); f.applied();
    QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(2, "different");
    QTRY_VERIFY(!f.writer.busy()); QVERIFY(!f.writer.confirmed()); QVERIFY(!f.writer.error().isEmpty());
  }
  void ownerLossRetiresIntentWithoutReplay() {
    Fixture f; READY(f);
    QVERIFY(f.writer.write(Key, "new")); QTRY_COMPARE(f.transport.commits.size(), 1);
    const auto stale = f.transport.commits.takeFirst();
    Q_EMIT f.transport.ownerChanged(":1.21");
    QVERIFY(!f.writer.busy()); QVERIFY(!f.writer.confirmed()); QVERIFY(!f.writer.error().isEmpty());
    Q_EMIT f.transport.commitReceived(stale.token, stale.owner, fakeCommitWire(SettingsWireStatus::Applied, 1, 2, {{Key, "new"}}));
    QTRY_COMPARE(f.transport.snapshots.size(), 1); f.snapshot(1, "old");
    QTRY_COMPARE(f.client.state(), ClientState::Ready);
    QTest::qWait(30); QVERIFY(f.transport.commits.isEmpty()); QVERIFY(!f.writer.confirmed());
  }
};
QTEST_GUILESS_MAIN(ConfirmedValueWriterTests)
#include "tst_confirmed_value_writer.moc"

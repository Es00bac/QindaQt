// SPDX-License-Identifier: LGPL-3.0-or-later
// Regression gate for "it asks me every time I log in" (ADR-0446): once the
// user allowed an app's shortcut set, a later run binding the same set gets
// the keys the user chose without a prompt; a changed set or a revoked row
// asks again; the remembered row lives in the PermissionStore table that
// Settings > Portal permissions lists and revokes.
#include "shortcut_portal_fixture.h"
#include <QSignalSpy>
#include <QtTest>
using namespace ShortcutFixture;
namespace {
QString keyOf(const FakeAuthority &authority, const QString &action) {
  const auto component = authority.componentOf(action);
  return authority.keys.value(component + QChar(0x1f) + action).value(0);
}
QString frameKey(const QJsonObject &frame, const QString &id) {
  for (const auto &row : frame.value("shortcuts").toArray())
    if (row.toObject().value("id").toString() == id) return row.toObject().value("key").toString();
  return {};
}
} // namespace
class ShortcutRememberedTest final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void approvedSetIsNotAskedAgain() {
    Portal portal;
    QVERIFY(portal.start());
    portal.ui.choose.insert("command_push_to_talk", "Ctrl+Alt+D");
    auto first = Portal::app();
    QCOMPARE(portal.create(first), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 1);
    QTRY_VERIFY(portal.store.rows.contains(portal.rowKey()));
    const auto row = portal.store.rows.value(portal.rowKey());
    QCOMPARE(row.permissions, (AppPermissions{{QString(), {QStringLiteral("yes")}}}));
    const auto record = decodeShortcutApproval(row.data.toString());
    QVERIFY(record);
    QCOMPARE(record->identity, QStringLiteral("token:gabbee_session_shortcuts"));
    // Next login: a new connection, the same app and the same set.
    Portal::quit(first);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    auto second = Portal::app();
    QCOMPARE(portal.create(second), 0U);
    QSignalSpy changed(portal.adaptor.get(), &GlobalShortcutsAdaptor::ShortcutsChanged);
    QCOMPARE(portal.bind(second, gabbee(), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 1);
    QCOMPARE(keyOf(portal.authority, "dictation_push_to_talk"), QStringLiteral("Media Next"));
    QCOMPARE(keyOf(portal.authority, "command_push_to_talk"), QStringLiteral("Ctrl+Alt+D"));
    QCOMPARE(changed.count(), 1);
    Portal::quit(second);
  }
  void changedSetAsksWithUnchangedRowsPrefilled() {
    Portal portal;
    QVERIFY(portal.start());
    portal.ui.choose.insert("command_push_to_talk", "Ctrl+Alt+D");
    auto first = Portal::app();
    QCOMPARE(portal.create(first), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind"), 0U);
    QTRY_VERIFY(portal.store.rows.contains(portal.rowKey()));
    Portal::quit(first);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    portal.ui.choose.clear();
    auto second = Portal::app();
    QCOMPARE(portal.create(second), 0U);
    QCOMPARE(portal.bind(second, gabbee("F9"), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 2);
    QCOMPARE(frameKey(portal.ui.last, "dictation_push_to_talk"), QStringLiteral("F9"));
    QCOMPARE(frameKey(portal.ui.last, "command_push_to_talk"), QStringLiteral("Ctrl+Alt+D"));
    Portal::quit(second);
  }
  void revokedApprovalAsksAgain() {
    Portal portal;
    QVERIFY(portal.start());
    auto first = Portal::app();
    QCOMPARE(portal.create(first), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind"), 0U);
    QTRY_VERIFY(portal.store.rows.contains(portal.rowKey()));
    Portal::quit(first);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    portal.store.rows.remove(portal.rowKey()); // Settings > Revoke
    auto second = Portal::app();
    QCOMPARE(portal.create(second), 0U);
    QCOMPARE(portal.bind(second, gabbee(), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 2);
    Portal::quit(second);
  }
  // The Oct 28 / Nov 3 / Nov 5 failure: the provider restarted behind the
  // lock screen was refused a session and stayed without hotkeys.
  void restartBehindTheLockScreenRebindsSilently() {
    Portal portal;
    QVERIFY(portal.start());
    auto first = Portal::app();
    QCOMPARE(portal.create(first), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind"), 0U);
    QTRY_VERIFY(portal.store.rows.contains(portal.rowKey()));
    Portal::quit(first);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    portal.ui.unlocked = false;
    auto restarted = Portal::app();
    QCOMPARE(portal.create(restarted), 0U);
    QCOMPARE(portal.bind(restarted, gabbee(), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 1);
    QCOMPARE(portal.authority.keys.size(), 2);
    QSignalSpy pressed(portal.adaptor.get(), &GlobalShortcutsAdaptor::Activated);
    const auto component = portal.authority.componentOf("dictation_push_to_talk");
    Q_EMIT portal.native->activated(component, "dictation_push_to_talk", 5);
    QCOMPARE(pressed.count(), 0);
    portal.ui.unlocked = true;
    Q_EMIT portal.native->activated(component, "dictation_push_to_talk", 6);
    QCOMPARE(pressed.count(), 1);
    // Nothing remembered for this app: no editor behind the lock, no grant.
    portal.ui.unlocked = false;
    auto stranger = Portal::app();
    QCOMPARE(portal.create(stranger, "other_token"), 0U);
    QCOMPARE(portal.bind(stranger, {{"x", {{"description", "Other"}}}}, "bind", "other_token"), 2U);
    QCOMPARE(portal.ui.asked, 1);
    Portal::quit(restarted);
    Portal::quit(stranger);
  }
  void sandboxedAppsAreRememberedByAppId() {
    Portal portal;
    QVERIFY(portal.start());
    auto first = Portal::app();
    QCOMPARE(portal.create(first, "random_one", "org.example.App"), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind", "random_one"), 0U);
    QTRY_VERIFY(portal.store.rows.contains(portal.rowKey("org.example.App")));
    QCOMPARE(portal.store.rows.value(portal.rowKey("org.example.App")).permissions,
             (AppPermissions{{QStringLiteral("org.example.App"), {QStringLiteral("yes")}}}));
    Portal::quit(first);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    auto second = Portal::app();
    QCOMPARE(portal.create(second, "random_two", "org.example.App"), 0U);
    QCOMPARE(portal.bind(second, gabbee(), "bind", "random_two"), 0U);
    QCOMPARE(portal.ui.asked, 1);
    // Another app id never inherits the grant, even with the same set.
    auto other = Portal::app();
    QCOMPARE(portal.create(other, "random_three", "org.example.Other"), 0U);
    Portal::quit(second);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    QCOMPARE(portal.bind(other, gabbee(), "bind", "random_three"), 0U);
    QCOMPARE(portal.ui.asked, 2);
    Portal::quit(other);
  }
  void fullTableRemembersNothingNew() {
    Portal portal;
    QVERIFY(portal.start());
    for (int i = 0; i < kShortcutApprovalLimit; ++i)
      portal.store.rows.insert(QString::fromLatin1(kShortcutApprovalTable) + QStringLiteral("/filler%1").arg(i), {});
    auto first = Portal::app();
    QCOMPARE(portal.create(first), 0U);
    QCOMPARE(portal.bind(first, gabbee(), "bind"), 0U);
    QTest::qWait(200);
    QVERIFY(!portal.store.rows.contains(portal.rowKey()));
    QCOMPARE(portal.store.rows.size(), kShortcutApprovalLimit);
    Portal::quit(first);
  }
};
QTEST_GUILESS_MAIN(ShortcutRememberedTest)
#include "tst_shortcut_remembered.moc"

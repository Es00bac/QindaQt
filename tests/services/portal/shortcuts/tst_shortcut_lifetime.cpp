// SPDX-License-Identifier: LGPL-3.0-or-later
// Regression gate for "dictation hotkeys stop working" (ADR-0446): a lock,
// a lock-state probe blip or a failed re-bind must leave bound shortcut
// sessions working; only a press is suppressed while the session is locked.
#include "shortcut_portal_fixture.h"
#include "shortcut_ui.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <qindaqt/services/portal/access_consent.h>
#include <qindaqt/services/portal/session_binding.h>
using namespace ShortcutFixture;
namespace {
class LockableConsent final : public AccessConsent {
public:
  bool admitted() const override { return true; }
  void ask(RequestToken, const AccessQuestion &) override {}
  void cancel(RequestToken) override {}
};
} // namespace
class ShortcutLifetimeTest final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  // The production editor port must not turn a lock into authority loss:
  // the adaptor answers authorityLost() by closing every shortcut session.
  void lockIsNotShortcutAuthorityLoss() {
    QTemporaryDir runtime;
    QVERIFY(runtime.isValid());
    PortalSessionBinding binding(QDBusConnection::sessionBus(), runtime.path());
    LockableConsent consent;
    ProcessShortcuts editor(binding, consent, QString());
    QSignalSpy lost(&editor, &ShortcutUi::authorityLost);
    Q_EMIT consent.authorityLost(); // what every lock and Unknown blip sends
    QCoreApplication::processEvents();
    QCOMPARE(lost.count(), 0);
  }
  void lockedSessionSuppressesPressesAndKeepsItsBinding() {
    Portal portal;
    QVERIFY(portal.start());
    auto app = Portal::app();
    QCOMPARE(portal.create(app), 0U);
    QCOMPARE(portal.bind(app, gabbee(), "bind"), 0U);
    QCOMPARE(portal.ui.asked, 1);
    const auto component = portal.authority.componentOf("dictation_push_to_talk");
    QVERIFY(!component.isEmpty());
    QSignalSpy pressed(portal.adaptor.get(), &GlobalShortcutsAdaptor::Activated);
    QSignalSpy released(portal.adaptor.get(), &GlobalShortcutsAdaptor::Deactivated);
    // Lock: the editor port withdraws admission and the composition retires
    // every open request (foundation_composition does this on consent loss).
    portal.ui.unlocked = false;
    portal.requests->retireAll();
    Q_EMIT portal.native->activated(component, "dictation_push_to_talk", 10);
    QCoreApplication::processEvents();
    QCOMPARE(pressed.count(), 0);
    QCOMPARE(portal.authority.keys.size(), 2);
    // Unlock: the same session delivers again, with no re-bind and no prompt.
    portal.ui.unlocked = true;
    Q_EMIT portal.native->activated(component, "dictation_push_to_talk", 11);
    Q_EMIT portal.native->deactivated(component, "dictation_push_to_talk", 12);
    QCOMPARE(pressed.count(), 1);
    QCOMPARE(pressed.first().first().value<QDBusObjectPath>().path(), Portal::session(app));
    QCOMPARE(released.count(), 1);
    QCOMPARE(portal.ui.asked, 1);
    Portal::quit(app);
  }
  // An editor interrupted by a lock (or left unanswered) fails that request
  // only; the session's existing binding keeps working.
  void failedRebindKeepsTheBoundSession() {
    Portal portal;
    QVERIFY(portal.start());
    auto app = Portal::app();
    QCOMPARE(portal.create(app), 0U);
    QCOMPARE(portal.bind(app, gabbee(), "bind"), 0U);
    const auto component = portal.authority.componentOf("dictation_push_to_talk");
    portal.ui.answer = false;
    const auto rebind = portal.bindAsync(app, gabbee("F9"), "rebind");
    QTRY_COMPARE(portal.ui.asked, 2);
    portal.ui.unlocked = false;
    portal.requests->retireAll();
    const auto refused = wait(rebind);
    QCOMPARE(refused.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(refused.arguments().first().toUInt(), 2U);
    QCOMPARE(portal.authority.keys.value(component + QChar(0x1f) + "dictation_push_to_talk"),
             QStringList{QStringLiteral("Media Next")});
    portal.ui.unlocked = true;
    QSignalSpy pressed(portal.adaptor.get(), &GlobalShortcutsAdaptor::Activated);
    Q_EMIT portal.native->activated(component, "dictation_push_to_talk", 20);
    QCOMPARE(pressed.count(), 1);
    Portal::quit(app);
  }
  // Ending the app, its frontend or the display still ends its session.
  void realLifetimeLossStillEndsTheSession() {
    Portal portal;
    QVERIFY(portal.start());
    auto app = Portal::app();
    QCOMPARE(portal.create(app), 0U);
    QCOMPARE(portal.bind(app, gabbee(), "bind"), 0U);
    QCOMPARE(portal.authority.keys.size(), 2);
    Portal::quit(app);
    QTRY_VERIFY(portal.authority.keys.isEmpty());
    auto next = Portal::app();
    QCOMPARE(portal.create(next), 0U);
    QCOMPARE(portal.bind(next, gabbee(), "bind"), 0U);
    QCOMPARE(portal.authority.keys.size(), 2);
    Q_EMIT portal.ui.authorityLost();
    QVERIFY(portal.authority.keys.isEmpty());
    Portal::quit(next);
  }
};
QTEST_GUILESS_MAIN(ShortcutLifetimeTest)
#include "tst_shortcut_lifetime.moc"

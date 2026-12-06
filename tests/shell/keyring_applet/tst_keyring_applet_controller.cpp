// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_applet_controller.h"
#include "keyring_applet_test_support.h"

#include <QSignalSpy>
#include <QtTest>

using namespace QindaQt::Shell::KeyringApplet;
using namespace QindaQt::Shell::KeyringApplet::TestSupport;
using Action = KeyringClient::Action;
using Outcome = KeyringClient::Outcome;

class KeyringAppletControllerTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void startsFromTheClientsStatus();
    void followsEveryTransitionAndTellsQmlOnlyWhenSomethingChanged();
    void lockNowLocksOnlyAnUnlockedKeyring();
    void unlockDeclaresTheFixedReasonAndOnlyForALockedKeyring();
    void unlockReasonIsTheDocumentedSentence();
    void deniedControlKeepsTheReadViewButNoActionRuns();
    void deniedReadNeverTouchesTheClient();
    void aNullClientIsTreatedAsADeniedRead();
    void busyBlocksASecondActionUntilTheFirstFinishes();
    void anActionThatFinishesBeforeItReturnsDoesNotLeaveTheControllerBusy();
    void failedAndTimedOutActionsExplainThemselvesButDismissalDoesNot();
    void refreshAsksTheClientAndClearsAStaleError();
    void openPasswordsAndKeysUsesTheLauncherSeam();
};

namespace {

struct Harness final {
    FakeKeyringClient client;
    KeyringAppletController controller;
    explicit Harness(const KeyringStatus &status, const bool read = true, const bool control = true)
        : client()
        , controller((client.current = status, &client), read, control)
    {
    }
};

} // namespace

void KeyringAppletControllerTests::startsFromTheClientsStatus()
{
    Harness locked_(locked());
    QCOMPARE(locked_.controller.state(), QStringLiteral("locked"));
    QCOMPARE(locked_.controller.tooltip(), QStringLiteral("Keyring locked"));
    QVERIFY(locked_.controller.canUnlock());
    QVERIFY(!locked_.controller.canLock());

    Harness absent(unavailable());
    QCOMPARE(absent.controller.state(), QStringLiteral("unavailable"));
    QCOMPARE(absent.controller.tooltip(), QStringLiteral("Keyring service unavailable"));
    QVERIFY(!absent.controller.canLock());
    QVERIFY(!absent.controller.canUnlock());
}

void KeyringAppletControllerTests::followsEveryTransitionAndTellsQmlOnlyWhenSomethingChanged()
{
    Harness h(unavailable());
    QSignalSpy changed(&h.controller, &KeyringAppletController::modelChanged);

    h.client.setStatus(unknown());
    QCOMPARE(h.controller.state(), QStringLiteral("unknown"));
    h.client.setStatus(unlocked());
    QCOMPARE(h.controller.state(), QStringLiteral("unlocked"));
    QCOMPARE(h.controller.tooltip(), QStringLiteral("Keyring unlocked"));
    QCOMPARE(h.controller.iconName(), QStringLiteral("object-unlocked-symbolic"));
    h.client.setStatus(locked());
    QCOMPARE(h.controller.state(), QStringLiteral("locked"));
    QCOMPARE(h.controller.iconName(), QStringLiteral("object-locked-symbolic"));
    h.client.setStatus(noDefault());
    QCOMPARE(h.controller.state(), QStringLiteral("none"));
    h.client.setStatus(unavailable());
    QCOMPARE(h.controller.state(), QStringLiteral("unavailable"));
    QCOMPARE(changed.count(), 5);

    // The same status again changes nothing the user can see.
    changed.clear();
    h.client.setStatus(unavailable());
    QCOMPARE(changed.count(), 0);
}

void KeyringAppletControllerTests::lockNowLocksOnlyAnUnlockedKeyring()
{
    Harness unlockedKeyring(unlocked());
    unlockedKeyring.controller.lockNow();
    QCOMPARE(unlockedKeyring.client.calls, QStringList{QStringLiteral("lock")});

    for (const KeyringStatus &status : {locked(), unavailable(), unknown(), noDefault()}) {
        Harness h(status);
        h.controller.lockNow();
        QVERIFY2(h.client.calls.isEmpty(), qPrintable(h.controller.state()));
    }
}

void KeyringAppletControllerTests::unlockDeclaresTheFixedReasonAndOnlyForALockedKeyring()
{
    Harness lockedKeyring(locked());
    lockedKeyring.controller.unlock();
    // The reason travels as the argument of the one and only unlock call, so
    // the client cannot unlock without it.
    QCOMPARE(lockedKeyring.client.calls,
             QStringList{QStringLiteral("unlock:You chose Unlock in the top bar.")});

    for (const KeyringStatus &status : {unlocked(), unavailable(), unknown(), noDefault()}) {
        Harness h(status);
        h.controller.unlock();
        QVERIFY2(h.client.calls.isEmpty(), qPrintable(h.controller.state()));
    }
}

void KeyringAppletControllerTests::unlockReasonIsTheDocumentedSentence()
{
    QCOMPARE(KeyringAppletController::unlockReason(),
             QStringLiteral("You chose Unlock in the top bar."));
}

void KeyringAppletControllerTests::deniedControlKeepsTheReadViewButNoActionRuns()
{
    Harness unlockedKeyring(unlocked(), true, false);
    QCOMPARE(unlockedKeyring.controller.state(), QStringLiteral("unlocked"));
    QVERIFY(!unlockedKeyring.controller.canLock());
    unlockedKeyring.controller.lockNow();
    QVERIFY(unlockedKeyring.client.calls.isEmpty());

    Harness lockedKeyring(locked(), true, false);
    QVERIFY(!lockedKeyring.controller.canUnlock());
    lockedKeyring.controller.unlock();
    QVERIFY(lockedKeyring.client.calls.isEmpty());
}

void KeyringAppletControllerTests::deniedReadNeverTouchesTheClient()
{
    Harness h(unlocked(), false, true);
    QCOMPARE(h.controller.state(), QStringLiteral("unavailable"));
    QVERIFY(!h.controller.canLock());
    QVERIFY(!h.controller.canUnlock());
    h.controller.lockNow();
    h.controller.unlock();
    h.controller.refresh();
    h.client.setStatus(locked()); // a status change is not even observed
    QCOMPARE(h.controller.state(), QStringLiteral("unavailable"));
    QVERIFY(h.client.calls.isEmpty());
}

void KeyringAppletControllerTests::aNullClientIsTreatedAsADeniedRead()
{
    KeyringAppletController controller(nullptr, true, true);
    QCOMPARE(controller.state(), QStringLiteral("unavailable"));
    controller.lockNow();
    controller.unlock();
    controller.refresh();
    QVERIFY(!controller.busy());
}

void KeyringAppletControllerTests::busyBlocksASecondActionUntilTheFirstFinishes()
{
    Harness h(unlocked());
    h.client.autoFinish = false;
    h.controller.lockNow();
    QVERIFY(h.controller.busy());
    QVERIFY(!h.controller.canLock());
    h.controller.lockNow();
    QCOMPARE(h.client.calls, QStringList{QStringLiteral("lock")});

    h.client.finish(Action::Lock, Outcome::Succeeded);
    QVERIFY(!h.controller.busy());
    QVERIFY(h.controller.canLock());
}

void KeyringAppletControllerTests::anActionThatFinishesBeforeItReturnsDoesNotLeaveTheControllerBusy()
{
    Harness h(locked());
    h.client.autoFinish = true;
    h.controller.unlock();
    QVERIFY(!h.controller.busy());
    QVERIFY(h.controller.errorText().isEmpty());
}

void KeyringAppletControllerTests::failedAndTimedOutActionsExplainThemselvesButDismissalDoesNot()
{
    Harness h(locked());
    h.client.nextOutcome = Outcome::Failed;
    h.controller.unlock();
    QCOMPARE(h.controller.errorText(), QStringLiteral("Could not unlock your keyring."));

    h.client.nextOutcome = Outcome::TimedOut;
    h.controller.unlock();
    QCOMPARE(h.controller.errorText(), QStringLiteral("Could not unlock your keyring."));

    // Cancelling the unlock window is the owner's choice, not an error.
    h.client.nextOutcome = Outcome::Dismissed;
    h.controller.unlock();
    QVERIFY(h.controller.errorText().isEmpty());

    Harness lockFailure(unlocked());
    lockFailure.client.nextOutcome = Outcome::Failed;
    lockFailure.controller.lockNow();
    QCOMPARE(lockFailure.controller.errorText(), QStringLiteral("Could not lock your keyring."));
    lockFailure.client.nextOutcome = Outcome::Succeeded;
    lockFailure.controller.lockNow();
    QVERIFY(lockFailure.controller.errorText().isEmpty());
}

void KeyringAppletControllerTests::refreshAsksTheClientAndClearsAStaleError()
{
    Harness h(locked());
    h.client.nextOutcome = Outcome::Failed;
    h.controller.unlock();
    QVERIFY(!h.controller.errorText().isEmpty());
    h.client.calls.clear();
    QSignalSpy changed(&h.controller, &KeyringAppletController::modelChanged);

    h.controller.refresh();
    QCOMPARE(h.client.calls, QStringList{QStringLiteral("refresh")});
    QVERIFY(h.controller.errorText().isEmpty());
    QCOMPARE(changed.count(), 1);
}

void KeyringAppletControllerTests::openPasswordsAndKeysUsesTheLauncherSeam()
{
    Harness h(unlocked());
    QVERIFY(!h.controller.canOpenSettings());
    h.controller.openPasswordsAndKeys(); // no seam: a quiet no-op

    QSignalSpy canOpen(&h.controller, &KeyringAppletController::canOpenSettingsChanged);
    int opened = 0;
    h.controller.setSettingsLaunch([&opened] {
        ++opened;
        return true;
    });
    QVERIFY(h.controller.canOpenSettings());
    QCOMPARE(canOpen.count(), 1);
    h.controller.openPasswordsAndKeys();
    QCOMPARE(opened, 1);
    // Opening Settings needs neither a keyring grant nor a keyring state.
    Harness denied(unavailable(), false, false);
    denied.controller.setSettingsLaunch([&opened] {
        ++opened;
        return true;
    });
    denied.controller.openPasswordsAndKeys();
    QCOMPARE(opened, 2);
}

QTEST_GUILESS_MAIN(KeyringAppletControllerTests)
#include "tst_keyring_applet_controller.moc"

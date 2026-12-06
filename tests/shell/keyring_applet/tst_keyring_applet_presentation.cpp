// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_applet_test_support.h"

#include <qindaqt/shell/keyring_applet/keyring_applet_presentation.h>

#include <QtTest>

using namespace QindaQt::Shell::KeyringApplet;
using namespace QindaQt::Shell::KeyringApplet::TestSupport;

class KeyringAppletPresentationTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void absentServiceIsNeutralAndDisablesBothActions();
    void presentServiceThatHasNotAnsweredIsUnknown();
    void answeredServiceWithoutDefaultCollectionIsNoKeyring();
    void lockedKeyringOffersOnlyUnlock();
    void unlockedKeyringOffersOnlyLock();
    void guardsAreReadInOrderSoStaleLockedBitsAreIgnored();
    void everyStatusCombinationHasExactlyOneStateAndNoDoubleAction();
    void stateTokensAreStable();
};

void KeyringAppletPresentationTests::absentServiceIsNeutralAndDisablesBothActions()
{
    const auto model = projectKeyringApplet(unavailable());
    QCOMPARE(toString(model.state), QStringLiteral("unavailable"));
    QCOMPARE(model.tooltip, QStringLiteral("Keyring service unavailable"));
    QCOMPARE(model.iconColorRole, QStringLiteral("muted"));
    QVERIFY(!model.canLock);
    QVERIFY(!model.canUnlock);
    QVERIFY(!model.stateText.isEmpty());
}

void KeyringAppletPresentationTests::presentServiceThatHasNotAnsweredIsUnknown()
{
    const auto model = projectKeyringApplet(unknown());
    QCOMPARE(toString(model.state), QStringLiteral("unknown"));
    QCOMPARE(model.tooltip, QStringLiteral("Keyring status unknown"));
    QCOMPARE(model.iconColorRole, QStringLiteral("muted"));
    QVERIFY(!model.canLock);
    QVERIFY(!model.canUnlock);
}

void KeyringAppletPresentationTests::answeredServiceWithoutDefaultCollectionIsNoKeyring()
{
    const auto model = projectKeyringApplet(noDefault());
    QCOMPARE(toString(model.state), QStringLiteral("none"));
    QCOMPARE(model.tooltip, QStringLiteral("No keyring yet"));
    QVERIFY(!model.canLock);
    QVERIFY(!model.canUnlock);
}

void KeyringAppletPresentationTests::lockedKeyringOffersOnlyUnlock()
{
    const auto model = projectKeyringApplet(locked());
    QCOMPARE(toString(model.state), QStringLiteral("locked"));
    QCOMPARE(model.tooltip, QStringLiteral("Keyring locked"));
    QCOMPARE(model.stateText,
             QStringLiteral("Your keyring is locked. Apps that need saved passwords will ask "
                            "you to unlock it."));
    QCOMPARE(model.iconName, QStringLiteral("object-locked-symbolic"));
    QCOMPARE(model.iconColorRole, QStringLiteral("warning"));
    QVERIFY(model.canUnlock);
    QVERIFY(!model.canLock);
}

void KeyringAppletPresentationTests::unlockedKeyringOffersOnlyLock()
{
    const auto model = projectKeyringApplet(unlocked());
    QCOMPARE(toString(model.state), QStringLiteral("unlocked"));
    QCOMPARE(model.tooltip, QStringLiteral("Keyring unlocked"));
    QCOMPARE(model.stateText,
             QStringLiteral("Your keyring is unlocked. It stays unlocked until you lock it."));
    QCOMPARE(model.iconName, QStringLiteral("object-unlocked-symbolic"));
    QCOMPARE(model.iconColorRole, QStringLiteral("success"));
    QVERIFY(model.canLock);
    QVERIFY(!model.canUnlock);
}

void KeyringAppletPresentationTests::guardsAreReadInOrderSoStaleLockedBitsAreIgnored()
{
    // A client that leaves `locked` true after the service vanished must not
    // make an absent keyring look locked, and a stale `hasDefault` must not
    // survive an unanswered read.
    KeyringStatus staleAbsent;
    staleAbsent.known = true;
    staleAbsent.hasDefault = true;
    staleAbsent.locked = true;
    QCOMPARE(toString(projectKeyringApplet(staleAbsent).state), QStringLiteral("unavailable"));

    KeyringStatus staleUnknown = unknown();
    staleUnknown.hasDefault = true;
    staleUnknown.locked = false;
    QCOMPARE(toString(projectKeyringApplet(staleUnknown).state), QStringLiteral("unknown"));

    KeyringStatus staleNone = noDefault();
    staleNone.locked = true;
    QCOMPARE(toString(projectKeyringApplet(staleNone).state), QStringLiteral("none"));
}

void KeyringAppletPresentationTests::everyStatusCombinationHasExactlyOneStateAndNoDoubleAction()
{
    for (int bits = 0; bits < 16; ++bits) {
        KeyringStatus status;
        status.serviceAvailable = (bits & 1) != 0;
        status.known = (bits & 2) != 0;
        status.hasDefault = (bits & 4) != 0;
        status.locked = (bits & 8) != 0;
        const auto model = projectKeyringApplet(status);
        QVERIFY2(!(model.canLock && model.canUnlock), qPrintable(QString::number(bits)));
        QVERIFY2(!model.tooltip.isEmpty(), qPrintable(QString::number(bits)));
        QVERIFY2(!model.stateText.isEmpty(), qPrintable(QString::number(bits)));
        QVERIFY2(!model.iconName.isEmpty(), qPrintable(QString::number(bits)));
        QVERIFY2(model.iconName.endsWith(QStringLiteral("-symbolic")), qPrintable(QString::number(bits)));
        QCOMPARE(projectKeyringApplet(status), model); // deterministic
    }
}

void KeyringAppletPresentationTests::stateTokensAreStable()
{
    // QML compares these strings; renaming one breaks the popup silently.
    QCOMPARE(toString(AppletState::Unavailable), QStringLiteral("unavailable"));
    QCOMPARE(toString(AppletState::Unknown), QStringLiteral("unknown"));
    QCOMPARE(toString(AppletState::NoKeyring), QStringLiteral("none"));
    QCOMPARE(toString(AppletState::Locked), QStringLiteral("locked"));
    QCOMPARE(toString(AppletState::Unlocked), QStringLiteral("unlocked"));
}

QTEST_APPLESS_MAIN(KeyringAppletPresentationTests)
#include "tst_keyring_applet_presentation.moc"

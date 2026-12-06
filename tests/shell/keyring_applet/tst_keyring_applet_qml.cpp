// SPDX-License-Identifier: GPL-3.0-or-later
#include "../applet_capture_fixture.h"
#include "../icon_resolution_test_fixture.h"
#include "desktop_controls_qml_test_support.h"
#include "keyring_applet_controller.h"
#include "keyring_applet_test_support.h"

#include <QAccessible>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include <memory>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_KeyringAppletPlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace QindaQt::Shell::KeyringApplet;
using namespace QindaQt::Shell::KeyringApplet::TestSupport;

namespace {

QList<QQuickItem *> itemsNamed(QQuickItem *root, const QString &name)
{
    QList<QQuickItem *> matches;
    if (root->objectName() == name) matches.append(root);
    for (QQuickItem *child : root->childItems()) matches.append(itemsNamed(child, name));
    return matches;
}

struct Harness final {
    FakeKeyringClient client;
    KeyringAppletController controller;
    QQmlEngine engine;
    std::unique_ptr<QObject> owned;
    QQuickItem *root = nullptr;
    QQuickWindow window;
    int settingsOpened = 0;

    explicit Harness(const KeyringStatus &status, const bool control = true)
        : client()
        , controller((client.current = status, &client), true, control)
    {
        controller.setSettingsLaunch([this] {
            ++settingsOpened;
            return true;
        });
    }

    bool load(QString *error)
    {
        engine.addImportPath(QStringLiteral(QINDAQT_KEYRING_APPLET_QML_IMPORT_PATH));
        if (!QindaQt::Tests::DesktopControls::publishTokens(engine)) {
            *error = QStringLiteral("token publication failed");
            return false;
        }
        // Review captures (QINDAQT_APPLET_CAPTURE_DIR) draw the real shipped
        // padlock glyphs; every assertion run uses the flat-colour fixture theme,
        // which still proves the provider path resolves the names.
        if (!qEnvironmentVariable("QINDAQT_APPLET_CAPTURE_DIR").isEmpty()) {
            if (!QindaQt::Shell::Icons::IconRuntime::install(
                    engine, {QStringLiteral(QINDAQT_SOURCE_DIR "/data/icons")},
                    {QStringLiteral("QindaQt")})) {
                *error = QStringLiteral("could not install the shipped QindaQt icon theme");
                return false;
            }
        } else if (!QindaQt::Tests::installResolvedIconFixture(
                       engine, QStringLiteral(QINDAQT_KEYRING_APPLET_ICON_FIXTURE_ROOT),
                       {QStringLiteral("object-locked-symbolic"),
                        QStringLiteral("object-unlocked-symbolic")},
                       error)) {
            return false;
        }
        QQmlComponent component(&engine);
        component.loadFromModule(QStringLiteral("QindaQt.Shell.KeyringApplet"),
                                 QStringLiteral("KeyringApplet"));
        if (!component.isReady()) {
            *error = component.errorString();
            return false;
        }
        owned.reset(component.createWithInitialProperties(
            {{QStringLiteral("access"), QVariant::fromValue(&controller)},
             {QStringLiteral("theme"), QVariantMap{{QStringLiteral("cornerRadius"), 8}}}}));
        root = qobject_cast<QQuickItem *>(owned.get());
        if (root == nullptr) {
            *error = component.errorString();
            return false;
        }
        window.setGeometry(0, 0, 480, 30);
        root->setParentItem(window.contentItem());
        root->setSize(QSizeF(32, 28));
        window.show();
        for (int waited = 0; waited < 5'000 && !window.isExposed(); waited += 10) {
            QTest::qWait(10);
        }
        return window.isExposed();
    }

    QObject *popup() const { return root->findChild<QObject *>(QStringLiteral("keyringAppletPopup")); }
    QQuickItem *content() const
    {
        return popup() ? popup()->property("contentItem").value<QQuickItem *>() : nullptr;
    }
    QQuickItem *named(const QString &name) const
    {
        const auto found = itemsNamed(content(), name);
        return found.isEmpty() ? nullptr : found.constFirst();
    }
    QObject *glyph() const { return root->findChild<QObject *>(QStringLiteral("keyringAppletIcon")); }

    bool openWithKeyboard(QString *error)
    {
        auto *summary = root->findChild<QQuickItem *>(QStringLiteral("keyringAppletSummary"));
        summary->forceActiveFocus();
        QTest::keyClick(QGuiApplication::focusWindow(), Qt::Key_Space);
        for (int waited = 0; waited < 5'000 && !popup()->property("opened").toBool(); waited += 10) {
            QTest::qWait(10);
        }
        if (!popup()->property("opened").toBool()) {
            *error = QStringLiteral("popup did not open");
        }
        return popup()->property("opened").toBool();
    }

    void press(QQuickItem *button)
    {
        button->forceActiveFocus();
        QTest::keyClick(QGuiApplication::focusWindow(), Qt::Key_Space);
    }
};

} // namespace

class KeyringAppletQmlTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void unavailableChipIsAccessibleAndOffersOnlyDisabledLock();
    void glyphAndTooltipFollowTheKeyringState();
    void unlockedPopupStatesTheStateAndLocksByKeyboard();
    void lockedPopupUnlocksByKeyboardWithTheFixedReason();
    void openingThePopupRereadsTheKeyring();
    void openPasswordsAndKeysUsesTheSettingsSeam();
    void aFailedUnlockIsExplainedInThePopup();
    void withoutControlGrantNeitherActionIsOffered();
};

void KeyringAppletQmlTests::unavailableChipIsAccessibleAndOffersOnlyDisabledLock()
{
    Harness h(unavailable());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    auto *summary = h.root->findChild<QQuickItem *>(QStringLiteral("keyringAppletSummary"));
    QVERIFY(summary != nullptr);
    auto *iface = QAccessible::queryAccessibleInterface(summary);
    QVERIFY(iface != nullptr);
    QCOMPARE(iface->role(), QAccessible::Button);
    QVERIFY(iface->text(QAccessible::Name).contains(QStringLiteral("Keyring service unavailable")));

    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));
    auto *lock = h.named(QStringLiteral("keyringAppletLockButton"));
    QVERIFY(lock != nullptr && lock->isVisible());
    QVERIFY(!lock->isEnabled());
    auto *unlock = h.named(QStringLiteral("keyringAppletUnlockButton"));
    QVERIFY(unlock == nullptr || !unlock->isVisible());
    QVERIFY(captureApplet(h.content(), QStringLiteral("keyring-unavailable-popup")));
    // Nothing to hold on to when the service is away; the settings page is
    // still reachable.
    auto *open = h.named(QStringLiteral("keyringAppletOpenButton"));
    QVERIFY(open != nullptr && open->isEnabled());
}

void KeyringAppletQmlTests::glyphAndTooltipFollowTheKeyringState()
{
    Harness h(unlocked());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY(QindaQt::Tests::hasResolvedProviderSource(
        h.glyph(), QStringLiteral("object-unlocked-symbolic")));
    auto *summary = h.root->findChild<QQuickItem *>(QStringLiteral("keyringAppletSummary"));
    auto *iface = QAccessible::queryAccessibleInterface(summary);
    QVERIFY(iface->text(QAccessible::Name).contains(QStringLiteral("Keyring unlocked")));
    QVERIFY(captureApplet(h.root, QStringLiteral("keyring-unlocked-chip")));

    h.client.setStatus(locked());
    QTRY_VERIFY(QindaQt::Tests::hasResolvedProviderSource(
        h.glyph(), QStringLiteral("object-locked-symbolic")));
    QVERIFY(captureApplet(h.root, QStringLiteral("keyring-locked-chip")));
    QVERIFY(iface->text(QAccessible::Name).contains(QStringLiteral("Keyring locked")));
}

void KeyringAppletQmlTests::unlockedPopupStatesTheStateAndLocksByKeyboard()
{
    Harness h(unlocked());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));

    auto *text = h.named(QStringLiteral("keyringAppletStateText"));
    QVERIFY(text != nullptr);
    QCOMPARE(text->property("text").toString(),
             QStringLiteral("Your keyring is unlocked. It stays unlocked until you lock it."));
    auto *lock = h.named(QStringLiteral("keyringAppletLockButton"));
    auto *unlock = h.named(QStringLiteral("keyringAppletUnlockButton"));
    QVERIFY(lock != nullptr && lock->isVisible() && lock->isEnabled());
    QVERIFY(unlock == nullptr || !unlock->isVisible());
    QVERIFY(captureApplet(h.content(), QStringLiteral("keyring-unlocked-popup")));

    h.press(lock);
    QVERIFY(h.client.calls.contains(QStringLiteral("lock")));
    QTRY_VERIFY(!h.popup()->property("opened").toBool());
}

void KeyringAppletQmlTests::lockedPopupUnlocksByKeyboardWithTheFixedReason()
{
    Harness h(locked());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));

    auto *text = h.named(QStringLiteral("keyringAppletStateText"));
    QVERIFY(text != nullptr);
    QCOMPARE(text->property("text").toString(),
             QStringLiteral("Your keyring is locked. Apps that need saved passwords will ask "
                            "you to unlock it."));
    auto *lock = h.named(QStringLiteral("keyringAppletLockButton"));
    QVERIFY(lock == nullptr || !lock->isVisible());
    auto *unlock = h.named(QStringLiteral("keyringAppletUnlockButton"));
    QVERIFY(unlock != nullptr && unlock->isVisible() && unlock->isEnabled());
    QCOMPARE(unlock->property("text").toString(), QStringLiteral("Unlock…"));
    QVERIFY(captureApplet(h.content(), QStringLiteral("keyring-locked-popup")));

    h.press(unlock);
    QVERIFY(h.client.calls.contains(QStringLiteral("unlock:You chose Unlock in the top bar.")));
    QTRY_VERIFY(!h.popup()->property("opened").toBool());
}

void KeyringAppletQmlTests::openingThePopupRereadsTheKeyring()
{
    Harness h(unlocked());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY(!h.client.calls.contains(QStringLiteral("refresh")));
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));
    QVERIFY(h.client.calls.contains(QStringLiteral("refresh")));
}

void KeyringAppletQmlTests::openPasswordsAndKeysUsesTheSettingsSeam()
{
    Harness h(locked());
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));
    auto *open = h.named(QStringLiteral("keyringAppletOpenButton"));
    QVERIFY(open != nullptr && open->isVisible());
    QCOMPARE(open->property("text").toString(), QStringLiteral("Open Passwords & Keys"));
    h.press(open);
    QCOMPARE(h.settingsOpened, 1);
    QTRY_VERIFY(!h.popup()->property("opened").toBool());
}

void KeyringAppletQmlTests::aFailedUnlockIsExplainedInThePopup()
{
    Harness h(locked());
    h.client.nextOutcome = KeyringClient::Outcome::Failed;
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    h.controller.unlock();
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));
    // Opening re-reads and clears the stale message; a fresh failure shows.
    h.controller.unlock();
    auto *message = h.named(QStringLiteral("keyringAppletErrorText"));
    QVERIFY(message != nullptr);
    QTRY_VERIFY(message->isVisible());
    QCOMPARE(message->property("text").toString(), QStringLiteral("Could not unlock your keyring."));
}

void KeyringAppletQmlTests::withoutControlGrantNeitherActionIsOffered()
{
    Harness h(locked(), false);
    QString error;
    QVERIFY2(h.load(&error), qPrintable(error));
    QVERIFY2(h.openWithKeyboard(&error), qPrintable(error));
    auto *unlock = h.named(QStringLiteral("keyringAppletUnlockButton"));
    QVERIFY(unlock != nullptr && unlock->isVisible());
    QVERIFY(!unlock->isEnabled());
    h.client.setStatus(unlocked());
    auto *lock = h.named(QStringLiteral("keyringAppletLockButton"));
    QTRY_VERIFY(lock != nullptr && lock->isVisible());
    QVERIFY(!lock->isEnabled());
}

QTEST_MAIN(KeyringAppletQmlTests)
#include "tst_keyring_applet_qml.moc"

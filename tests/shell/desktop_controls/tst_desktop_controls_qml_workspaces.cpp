// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_controls_qml_test_support.h"
#include "desktop_controls_test_support.h"

#include "power_applet_controller.h"
#include "qindaqt/shell/desktop_controls/system_status_controller.h"
#include "support/fake_power_transport.h"

#include <QAccessible>
#include <QQmlExtensionPlugin>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_DesktopControlsPlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace QindaQt;
using namespace QindaQt::Shell::DesktopControls;
using namespace QindaQt::Tests::DesktopControls;

class DesktopControlsQmlWorkspaceTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void workspaceSwitcherIsKeyboardOperableAndAccessible();
    void workspaceRungsMarkTheCurrentDesktopAndSwitchThroughTheFacade();
    void workspaceRungsLayHorizontallyAndShowNamesOnRequest();
    void standardPresentationBuildsNoRungs();
    void workspaceTilesShowNamesAndUnavailableStateStaysIconOnly();
    void showDesktopButtonTogglesThroughTheFacade();
    void showDesktopLunaGlyphKeepsTheButtonAsInputSurface();
    void systemStatusOpensAWindowPopupWithLaneControls();
    void systemStatusSummaryIsClickableToItsLowerEdgeOnAStockPanelRow();
};

void DesktopControlsQmlWorkspaceTests::workspaceSwitcherIsKeyboardOperableAndAccessible()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("WorkspaceSwitcherApplet"), &workspaces.controller, &error),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());

    const auto tiles = host.visualItemsNamed(QStringLiteral("workspaceTile"));
    QCOMPARE(tiles.size(), 3);
    QVERIFY(host.item->implicitWidth() > 60);
    QAccessibleInterface *second = QAccessible::queryAccessibleInterface(tiles.at(1));
    QVERIFY(second != nullptr);
    QCOMPARE(second->role(), QAccessible::RadioButton);
    QVERIFY(second->text(QAccessible::Name).contains(QStringLiteral("Code")));
    QVERIFY(second->state().checked);
    QAccessibleInterface *first = QAccessible::queryAccessibleInterface(tiles.at(0));
    QVERIFY(!first->state().checked);

    tiles.at(0)->forceActiveFocus();
    QVERIFY(tiles.at(0)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Right);
    QVERIFY(tiles.at(1)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Right);
    QVERIFY(tiles.at(2)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Space);
    QCOMPARE(workspaces.transport.switchRequests.size(), 1);
    QCOMPARE(workspaces.transport.switchRequests.constLast().desktopId, QStringLiteral("ws-3"));

    // While the switch is pending every non-current tile is disabled.
    QVERIFY(!tiles.at(0)->isEnabled());
    workspaces.transport.finishSwitch(workspaces.transport.switchRequests.constLast(), true);
    workspaces.transport.change(QStringLiteral(":1.7"));
    workspaces.transport.reply(workspaces.transport.snapshotRequests.constLast(),
                               QindaQt::Tests::Workspaces::fixtureSnapshot(QStringLiteral("ws-3")));
    QTRY_VERIFY(tiles.at(0)->isEnabled());
    QVERIFY(QAccessible::queryAccessibleInterface(host.visualItemsNamed(
                QStringLiteral("workspaceTile")).at(2))->state().checked);
}

// ADR-0455: the `rungs` presentation. The facade contract (revision-echoing
// switchTo, keyboard focus, radio-button accessibility) is the strip's; only
// the look changes: one plate per desktop in compositor order, the current one
// wider and filled with the accent so it never rests on colour alone.
void DesktopControlsQmlWorkspaceTests::workspaceRungsMarkTheCurrentDesktopAndSwitchThroughTheFacade()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("WorkspaceSwitcherApplet"), &workspaces.controller, &error,
                         true, false, 60, 120,
                         {{QStringLiteral("presentation"), QStringLiteral("rungs")}}),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());

    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceTile")).size(), 0);
    const auto rungs = host.visualItemsNamed(QStringLiteral("workspaceRung"));
    QCOMPARE(rungs.size(), 3);
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceRail")).size(), 2);
    for (const auto *rung : rungs) {
        QCOMPARE(rung->height(), 14.0);
    }
    // The fixture's current desktop is the second: 40 px wide, the rest 32.
    QCOMPARE(rungs.at(0)->width(), 28.0);
    QCOMPARE(rungs.at(1)->width(), 36.0);
    QCOMPARE(rungs.at(2)->width(), 28.0);
    // Compositor order, first desktop at the top, 4 px apart.
    QCOMPARE(rungs.at(1)->y() - rungs.at(0)->y(), 18.0);
    QCOMPARE(rungs.at(2)->y() - rungs.at(1)->y(), 18.0);
    // Centred on the ladder's axis.
    QCOMPARE(rungs.at(0)->x() + rungs.at(0)->width() / 2, rungs.at(1)->x() + rungs.at(1)->width() / 2);

    const auto plateColor = [](QQuickItem *rung) {
        auto *plate = rung->findChild<QQuickItem *>(QStringLiteral("workspaceRungPlate"));
        return plate != nullptr ? plate->property("color").value<QColor>() : QColor();
    };
    QVERIFY(plateColor(rungs.at(1)).isValid());
    QVERIFY(plateColor(rungs.at(1)) != plateColor(rungs.at(0)));
    QCOMPARE(plateColor(rungs.at(0)), plateColor(rungs.at(2)));
    const auto numeral = [](QQuickItem *rung) {
        return rung->findChild<QQuickItem *>(QStringLiteral("workspaceRungLabel"));
    };
    QCOMPARE(numeral(rungs.at(0))->property("text").toString(), QStringLiteral("1"));
    QCOMPARE(numeral(rungs.at(2))->property("text").toString(), QStringLiteral("3"));
    // ADR-0458: the numeral follows the type ramp (caption x 0.8 = 6.8 pt at
    // the default 10 pt, today's 9 px within a pixel), not a literal pixel size.
    const double numeralPoints = numeral(rungs.at(0))->property("font").value<QFont>().pointSizeF();
    QVERIFY2(qAbs(numeralPoints * 96.0 / 72.0 - 9.0) < 1.0, qPrintable(QString::number(numeralPoints)));

    QAccessibleInterface *second = QAccessible::queryAccessibleInterface(rungs.at(1));
    QVERIFY(second != nullptr);
    QCOMPARE(second->role(), QAccessible::RadioButton);
    QVERIFY(second->state().checked);
    QVERIFY(!QAccessible::queryAccessibleInterface(rungs.at(0))->state().checked);

    const auto finish = [&](const QString &currentId) {
        workspaces.transport.finishSwitch(workspaces.transport.switchRequests.constLast(), true);
        workspaces.transport.change(QStringLiteral(":1.7"));
        workspaces.transport.reply(workspaces.transport.snapshotRequests.constLast(),
                                   QindaQt::Tests::Workspaces::fixtureSnapshot(currentId));
    };
    const auto clickRung = [&](int index) {
        const auto current = host.visualItemsNamed(QStringLiteral("workspaceRung"));
        const QPointF scene = current.at(index)->mapToScene(QPointF(current.at(index)->width() / 2, 7));
        QTest::mouseClick(host.window.get(), Qt::LeftButton, Qt::NoModifier, scene.toPoint());
    };

    // A click switches, echoing the row's revision through the facade.
    clickRung(0);
    QTRY_COMPARE(workspaces.transport.switchRequests.size(), 1);
    QCOMPARE(workspaces.transport.switchRequests.constLast().desktopId, QStringLiteral("ws-1"));
    // Pending: every other rung is disabled until the compositor answers.
    QVERIFY(!host.visualItemsNamed(QStringLiteral("workspaceRung")).at(2)->isEnabled());
    finish(QStringLiteral("ws-1"));
    QTRY_VERIFY(host.visualItemsNamed(QStringLiteral("workspaceRung")).at(2)->isEnabled());
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceRung")).at(0)->width(), 36.0);

    // Keyboard: Down moves focus along the ladder, Space switches.
    auto after = host.visualItemsNamed(QStringLiteral("workspaceRung"));
    after.at(0)->forceActiveFocus();
    QVERIFY(after.at(0)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Down);
    QVERIFY(after.at(1)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Down);
    QVERIFY(after.at(2)->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Space);
    QCOMPARE(workspaces.transport.switchRequests.size(), 2);
    QCOMPARE(workspaces.transport.switchRequests.constLast().desktopId, QStringLiteral("ws-3"));
    finish(QStringLiteral("ws-3"));
    QTRY_VERIFY(host.visualItemsNamed(QStringLiteral("workspaceRung")).at(0)->isEnabled());
}

void DesktopControlsQmlWorkspaceTests::workspaceRungsLayHorizontallyAndShowNamesOnRequest()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("WorkspaceSwitcherApplet"), &workspaces.controller, &error,
                         false, false, 60, 28,
                         {{QStringLiteral("presentation"), QStringLiteral("rungs")}}),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    auto rungs = host.visualItemsNamed(QStringLiteral("workspaceRung"));
    QCOMPARE(rungs.size(), 3);
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceRail")).size(), 0);
    QCOMPARE(rungs.at(0)->width(), 22.0);
    QCOMPARE(rungs.at(0)->height(), 16.0);
    QCOMPARE(rungs.at(1)->width(), 28.0);
    QVERIFY(rungs.at(1)->x() > rungs.at(0)->x());
    QCOMPARE(rungs.at(1)->x() - (rungs.at(0)->x() + rungs.at(0)->width()), 4.0);
    // Vertically centred in the 28 px row (the host adds the 1 px margin).
    QVERIFY(qAbs(rungs.at(0)->mapToItem(host.item, QPointF(0, 8)).y() - host.item->height() / 2) <= 1.0);

    QVERIFY2(host.create(QStringLiteral("WorkspaceSwitcherApplet"), &workspaces.controller, &error,
                         false, false, 60, 28,
                         {{QStringLiteral("presentation"), QStringLiteral("rungs")},
                          {QStringLiteral("showNames"), true}}),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    const auto labels = host.visualItemsNamed(QStringLiteral("workspaceRungLabel"));
    QCOMPARE(labels.size(), 3);
    QCOMPARE(labels.at(0)->property("text").toString(), QStringLiteral("Main"));
}

void DesktopControlsQmlWorkspaceTests::standardPresentationBuildsNoRungs()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("WorkspaceSwitcherApplet"), &workspaces.controller, &error),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceTile")).size(), 3);
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceRung")).size(), 0);
    QCOMPARE(host.visualItemsNamed(QStringLiteral("workspaceRail")).size(), 0);
}

void DesktopControlsQmlWorkspaceTests::workspaceTilesShowNamesAndUnavailableStateStaysIconOnly()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("WorkspaceTilesApplet"), &workspaces.controller, &error, true),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    const auto labels = host.visualItemsNamed(QStringLiteral("workspaceTileLabel"));
    QCOMPARE(labels.size(), 3);
    QCOMPARE(labels.at(0)->property("text").toString(), QStringLiteral("Main"));
    QCOMPARE(labels.at(2)->property("text").toString(), QStringLiteral("Workspace 3"));

    workspaces.transport.announce(QString{}, QStringLiteral("compositor-owner-changed"));
    QTRY_COMPARE(host.visualItemsNamed(QStringLiteral("workspaceTile")).size(), 0);
    auto *placeholder = host.child<QQuickItem>(QStringLiteral("workspaceStripPlaceholder"));
    QVERIFY(placeholder != nullptr);
    QVERIFY(placeholder->isVisible());
    auto *strip = host.child<QQuickItem>(QStringLiteral("workspaceTilesStrip"));
    QVERIFY(strip != nullptr);
    QAccessibleInterface *stripInterface = QAccessible::queryAccessibleInterface(strip);
    QVERIFY(stripInterface != nullptr);
    QVERIFY(stripInterface->text(QAccessible::Description)
                .contains(QStringLiteral("compositor-owner-changed")));

    AppletHost detached;
    QVERIFY2(detached.create(QStringLiteral("WorkspaceTilesApplet"), nullptr, &error), qPrintable(error));
    QCOMPARE(detached.visualItemsNamed(QStringLiteral("workspaceTile")).size(), 0);
}

void DesktopControlsQmlWorkspaceTests::showDesktopButtonTogglesThroughTheFacade()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("ShowDesktopApplet"), &workspaces.controller, &error),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    auto *button = host.child<QQuickItem>(QStringLiteral("showDesktopButton"));
    QVERIFY(button != nullptr);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button);
    QVERIFY(interface != nullptr);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Show desktop"));
    QVERIFY(!interface->text(QAccessible::Description).isEmpty());

    button->forceActiveFocus();
    QVERIFY(button->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Return);
    QCOMPARE(workspaces.transport.showDesktopRequests.size(), 1);
    QCOMPARE(workspaces.transport.showDesktopRequests.constLast().showing, true);
    QVERIFY(!button->isEnabled()); // pending
    workspaces.transport.finishShowDesktop(workspaces.transport.showDesktopRequests.constLast(), true);
    workspaces.transport.change(QStringLiteral(":1.7"));
    workspaces.transport.reply(workspaces.transport.snapshotRequests.constLast(),
                               QindaQt::Tests::Workspaces::fixtureSnapshot(QStringLiteral("ws-2"), true));
    QTRY_VERIFY(button->isEnabled());
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Hide desktop"));
    QVERIFY(interface->state().checked);

    AppletHost detached;
    QVERIFY2(detached.create(QStringLiteral("ShowDesktopApplet"), nullptr, &error), qPrintable(error));
    auto *disabled = detached.child<QQuickItem>(QStringLiteral("showDesktopButton"));
    QVERIFY(disabled != nullptr);
    QVERIFY(!disabled->isEnabled());
}

// Worn Luna dressing (ADR-0124): a white glyph is painted beneath the fully
// transparent standard button, which stays the only input and accessibility
// surface; without `luna` nothing of the dressing is visible.
void DesktopControlsQmlWorkspaceTests::showDesktopLunaGlyphKeepsTheButtonAsInputSurface()
{
    WorkspaceStack workspaces;
    workspaces.publishReady();
    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("ShowDesktopApplet"), &workspaces.controller, &error),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    auto *button = host.child<QQuickItem>(QStringLiteral("showDesktopButton"));
    auto *icon = host.child<QQuickItem>(QStringLiteral("showDesktopLunaIcon"));
    QVERIFY(button != nullptr);
    QVERIFY(icon != nullptr);
    QVERIFY(!icon->isVisible());
    QCOMPARE(button->opacity(), 1.0);

    QVERIFY(host.root->setProperty("luna", true));
    QTRY_VERIFY(icon->isVisible());
    QCOMPARE(icon->property("name").toString(), QStringLiteral("user-desktop"));
    QCOMPARE(icon->property("color").value<QColor>(), QColor(Qt::white));
    QCOMPARE(button->opacity(), 0.0);

    button->forceActiveFocus();
    QVERIFY(button->hasActiveFocus());
    QTest::keyClick(host.window.get(), Qt::Key_Return);
    QCOMPARE(workspaces.transport.showDesktopRequests.size(), 1);
    QCOMPARE(workspaces.transport.showDesktopRequests.constLast().showing, true);
}

void DesktopControlsQmlWorkspaceTests::systemStatusOpensAWindowPopupWithLaneControls()
{
    QindaQt::Tests::FakePowerTransport transport;
    Power::PowerClient client(&transport);
    Shell::PowerApplet::PowerAppletController power(&client, true, true);
    client.start();
    transport.announceOwner(QStringLiteral(":1.42"));
    transport.reply(transport.fetches.constLast(), QindaQt::Tests::powerClientSnapshot());
    SystemStatusController status(nullptr, nullptr, &power, {false, false, false, false, true, true});

    AppletHost host;
    QString error;
    QVERIFY2(host.create(QStringLiteral("SystemStatusApplet"), &status, &error), qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());
    QCOMPARE(host.visualItemsNamed(QStringLiteral("systemStatusLaneIcon")).size(), 1);
    auto *summary = host.child<QQuickItem>(QStringLiteral("systemStatusSummary"));
    QVERIFY(summary != nullptr);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(summary);
    QVERIFY(interface != nullptr);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(interface->text(QAccessible::Name).startsWith(QStringLiteral("System status: ")));

    summary->forceActiveFocus();
    QTest::keyClick(host.window.get(), Qt::Key_Space);
    QObject *popup = host.child<QObject>(QStringLiteral("systemStatusPopup"));
    QVERIFY(popup != nullptr);
    QTRY_VERIFY(popup->property("opened").toBool());
    QCOMPARE(popup->property("popupType").toInt(), PopupTypeWindow);
    QTRY_COMPARE(host.visualItemsNamed(QStringLiteral("statusLaneProfileButton")).size(), 2);
    QQuickItem *powerSaver = nullptr;
    for (QQuickItem *button : host.visualItemsNamed(QStringLiteral("statusLaneProfileButton"))) {
        if (button->property("text").toString().startsWith(QStringLiteral("Power Saver"))) {
            powerSaver = button;
        }
    }
    QVERIFY(powerSaver != nullptr);
    QVERIFY(powerSaver->isEnabled());
    powerSaver->forceActiveFocus();
    QTRY_VERIFY(powerSaver->hasActiveFocus());
    keyClickFocused(host, Qt::Key_Space);
    QTRY_COMPARE(transport.operations.size(), 1);
    QCOMPARE(transport.operations.constLast().request.profileId, QStringLiteral("power-saver"));

    keyClickFocused(host, Qt::Key_Escape);
    QTRY_VERIFY(!popup->property("opened").toBool());
}

// The stock 30px top panel hands its applets a 26px row, which is shorter
// than this control's 28px implicit height. The summary button must still
// fill that row and stay pressable at its lower edge and trailing corner --
// the panel-side complement is the zone scroll-bar overlay proven in
// qindaqt.panel-geometry-offscreen.
void DesktopControlsQmlWorkspaceTests::systemStatusSummaryIsClickableToItsLowerEdgeOnAStockPanelRow()
{
    QindaQt::Tests::FakePowerTransport transport;
    Power::PowerClient client(&transport);
    Shell::PowerApplet::PowerAppletController power(&client, true, true);
    client.start();
    transport.announceOwner(QStringLiteral(":1.42"));
    transport.reply(transport.fetches.constLast(), QindaQt::Tests::powerClientSnapshot());
    SystemStatusController status(nullptr, nullptr, &power, {false, false, false, false, true, true});

    AppletHost host;
    QString error;
    constexpr int stockPanelRowHeight = 26;
    QVERIFY2(host.create(QStringLiteral("SystemStatusApplet"), &status, &error, false, false, 60,
                         stockPanelRowHeight),
             qPrintable(error));
    QTRY_VERIFY(host.window->isExposed());

    auto *summary = host.child<QQuickItem>(QStringLiteral("systemStatusSummary"));
    QVERIFY(summary != nullptr);
    // The button fills the row it was given rather than overhanging it.
    QCOMPARE(summary->height(), qreal(stockPanelRowHeight));
    QCOMPARE(summary->y(), qreal(0));

    QObject *popup = host.child<QObject>(QStringLiteral("systemStatusPopup"));
    QVERIFY(popup != nullptr);
    QVERIFY(!popup->property("opened").toBool());

    const auto pressAt = [&](const QPointF &local) {
        const QPointF scene = summary->mapToScene(local);
        QTest::mouseClick(host.window.get(), Qt::LeftButton, Qt::NoModifier, scene.toPoint());
    };

    pressAt(QPointF(summary->width() / 2, summary->height() - 1));
    QTRY_VERIFY2(popup->property("opened").toBool(),
                 "clicking the summary's lower edge must open the status popup");
    QMetaObject::invokeMethod(popup, "close");
    QTRY_VERIFY(!popup->property("opened").toBool());

    pressAt(QPointF(summary->width() - 1, summary->height() - 1));
    QTRY_VERIFY2(popup->property("opened").toBool(),
                 "clicking the summary's lower trailing corner must open the status popup");
    QMetaObject::invokeMethod(popup, "close");
    QTRY_VERIFY(!popup->property("opened").toBool());
}

QTEST_MAIN(DesktopControlsQmlWorkspaceTests)
#include "tst_desktop_controls_qml_workspaces.moc"

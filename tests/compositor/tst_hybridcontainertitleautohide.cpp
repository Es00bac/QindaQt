// SPDX-License-Identifier: GPL-3.0-or-later
//
// Placement of a maximized container whose title row is auto-hidden
// (ADR-0463): the outer frame starts the row's height above the maximize
// area, and every way of leaving that state puts the row back inside it.
// Shares the placement fixture, like the other behaviour splits.

#include "hybridcontainerplacement_fixture.h"

#include <QtTest>

namespace QindaQt::Compositor::KWinIntegration {
using namespace PlacementFixtures;

namespace {

const QString Group = QStringLiteral("group");
constexpr int Rows = 29;
// Fixture: restore frame (100,100) 800x600, work area (0,0) 1920x1040.
const QRect RestoreFrame(100, 100, 800, 600);
const QRect HiddenTitleFrame(0, -Rows, 1920, 1040 + Rows);

} // namespace

class HybridContainerTitleAutoHideTest final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void fullMaximizeStartsTheRowAboveTheArea();
    void insetMaximizeKeepsItsRowInside();
    void changingTheOptionRefitsMaximizedContainers();
    void titleDragRestoresUnderTheDroppedRow();
    void resizeBringsTheRowBackIntoTheArea();
    void rollingUpPutsTheStripInsideTheArea();
};

void HybridContainerTitleAutoHideTest::fullMaximizeStartsTheRowAboveTheArea()
{
    Fixture fixture;
    fixture.controller.setMaximizedTitleOffset(Rows);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), 0);
    QVERIFY(fixture.controller.maximize(Group));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), Rows);
    // Stable: a work-area refresh finds nothing to do.
    const auto requests = fixture.requestedFrames.size();
    QCOMPARE(fixture.controller.refreshMaximizedAreas(), QStringList{});
    QCOMPARE(fixture.requestedFrames.size(), requests);

    QVERIFY(fixture.controller.restore(Group));
    QCOMPARE(fixture.layout.outerFrame, RestoreFrame);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), 0);
    // A negative offset is no offset.
    fixture.controller.setMaximizedTitleOffset(-5);
    QVERIFY(fixture.controller.maximize(Group));
    QCOMPARE(fixture.layout.outerFrame, fixture.workArea);
}

void HybridContainerTitleAutoHideTest::insetMaximizeKeepsItsRowInside()
{
    Fixture plain;
    QVERIFY(plain.controller.maximizeFraction(Group, 0.8));
    const QRect inset = plain.layout.outerFrame;
    QVERIFY(inset != plain.workArea);

    // An inset maximize floats inside the area: a row above its frame would
    // be an unreachable title in plain sight.
    Fixture fixture;
    fixture.controller.setMaximizedTitleOffset(Rows);
    QVERIFY(fixture.controller.maximizeFraction(Group, 0.8));
    QCOMPARE(fixture.layout.outerFrame, inset);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), 0);
    // Growing it to a full maximize hides the row.
    QVERIFY(fixture.controller.maximizeFraction(Group, 1.0));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), Rows);
}

void HybridContainerTitleAutoHideTest::changingTheOptionRefitsMaximizedContainers()
{
    Fixture fixture;
    QVERIFY(fixture.controller.maximize(Group));
    QCOMPARE(fixture.layout.outerFrame, fixture.workArea);

    fixture.controller.setMaximizedTitleOffset(Rows);
    QCOMPARE(fixture.controller.refreshMaximizedAreas(), QStringList{});
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);

    fixture.controller.setMaximizedTitleOffset(0);
    QCOMPARE(fixture.controller.refreshMaximizedAreas(), QStringList{});
    QCOMPARE(fixture.layout.outerFrame, fixture.workArea);
    // The restore frame survived both re-fits.
    QVERIFY(fixture.controller.restore(Group));
    QCOMPARE(fixture.layout.outerFrame, RestoreFrame);
}

void HybridContainerTitleAutoHideTest::titleDragRestoresUnderTheDroppedRow()
{
    Fixture fixture;
    fixture.controller.setMaximizedTitleOffset(Rows);
    QVERIFY(fixture.controller.maximize(Group));

    // Pressed on the row dropped over the content, 10 px below the top of
    // the work area; Begin arrives after the drag threshold, 8 px lower.
    auto begin = moveIntent(HybridInput::IntentPhase::Begin, QPointF(0, 8));
    begin.position = QPointF(960, 18);
    const auto result = fixture.controller.handleMove(begin);
    QVERIFY2(result.accepted, qPrintable(result.message));
    QVERIFY(!fixture.controller.isMaximized(Group));
    // The restored row starts where the dropped one was painted, so the
    // pointer is still on it: top = area top + drag delta, never 29 higher.
    QCOMPARE(fixture.layout.outerFrame, QRect(560, 8, 800, 600));

    auto cancel = moveIntent(HybridInput::IntentPhase::Cancel, QPointF(0, 8));
    cancel.position = QPointF(960, 18);
    QVERIFY(fixture.controller.handleMove(cancel).accepted);
    QVERIFY(fixture.controller.isMaximized(Group));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
}

void HybridContainerTitleAutoHideTest::resizeBringsTheRowBackIntoTheArea()
{
    Fixture fixture;
    fixture.controller.setMaximizedTitleOffset(Rows);
    QVERIFY(fixture.controller.maximize(Group));

    // The keyboard resize of a maximized container (ADR-0282), committed
    // without moving an edge: the container is no longer maximized, so its
    // row must not be left above the work area where nothing drops it.
    QVERIFY(fixture.controller.handleResize(
        resizeIntent(HybridInput::IntentPhase::Begin)).accepted);
    QVERIFY(!fixture.controller.isMaximized(Group));
    QVERIFY(fixture.controller.handleResize(
        resizeIntent(HybridInput::IntentPhase::Commit)).accepted);
    QCOMPARE(fixture.layout.outerFrame, fixture.workArea);

    // Cancel instead returns to the hidden-row maximized frame.
    QVERIFY(fixture.controller.maximize(Group));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
    QVERIFY(fixture.controller.handleResize(
        resizeIntent(HybridInput::IntentPhase::Begin)).accepted);
    QVERIFY(fixture.controller.handleResize(
        resizeIntent(HybridInput::IntentPhase::Update, QPointF(-200, -100))).accepted);
    QCOMPARE(fixture.layout.outerFrame, QRect(0, 0, 1720, 940));
    QVERIFY(fixture.controller.handleResize(
        resizeIntent(HybridInput::IntentPhase::Cancel, QPointF(-200, -100))).accepted);
    QVERIFY(fixture.controller.isMaximized(Group));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
}

void HybridContainerTitleAutoHideTest::rollingUpPutsTheStripInsideTheArea()
{
    Fixture fixture;
    fixture.controller.setMaximizedTitleOffset(Rows);
    QVERIFY(fixture.controller.maximize(Group));

    QVERIFY(fixture.controller.shade(Group));
    const auto strip = fixture.controller.shadedFrame(Group);
    QVERIFY(strip);
    // Not under the panel: the strip is the only thing left to grab.
    QCOMPARE(strip->topLeft(), fixture.workArea.topLeft());
    // A rolled-up container has no hidden row to drop.
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), 0);

    QVERIFY(fixture.controller.unshade(Group));
    QVERIFY(fixture.controller.isMaximized(Group));
    QCOMPARE(fixture.layout.outerFrame, HiddenTitleFrame);
    QCOMPARE(fixture.controller.maximizedTitleOffset(Group), Rows);
}

} // namespace QindaQt::Compositor::KWinIntegration

QTEST_APPLESS_MAIN(QindaQt::Compositor::KWinIntegration::HybridContainerTitleAutoHideTest)

#include "tst_hybridcontainertitleautohide.moc"

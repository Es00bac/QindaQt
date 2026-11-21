// SPDX-License-Identifier: GPL-3.0-or-later
//
// When an auto-hidden maximized title bar is shown (ADR-0463): the dwell
// before it drops, the linger before it leaves, and what a press does.

#include "titlerevealpolicy.h"

#include <QtTest>

using namespace QindaQt::Compositor::KWinIntegration;

namespace {

// A 1920-wide output with a 32 px panel above a maximized window whose
// hidden bar is 28 px tall: the trigger zone is the panel plus two rows.
TitleRevealCandidate window(const QString &id = QStringLiteral("w1"))
{
    return {.kind = TitleRevealCandidate::Kind::Window,
            .id = id,
            .triggerZone = QRectF(0, 0, 1920, 34),
            .band = QRectF(0, 32, 1920, 28)};
}

const QPointF OnPanel(400, 10);
const QPointF OnBar(400, 45);
const QPointF InContent(400, 300);

} // namespace

class TitleRevealPolicyTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aRestingPointerDropsTheBarAfterTheDwell();
    void aPointerThatOnlyCrossesTheTopShowsNothing();
    void theBarStaysWhileThePointerIsOnItAndLingersAfterwards();
    void comingBackDuringTheLingerKeepsTheBar();
    void aPressElsewhereDismissesTheBarAtOnce();
    void aHeldPressKeepsTheBarWhereverThePointerGoes();
    void aNewCandidateRestartsTheDwell();
    void theShownBarFollowsItsOwnMovedRectangles();
};

void TitleRevealPolicyTests::aRestingPointerDropsTheBarAfterTheDwell()
{
    TitleRevealPolicy policy({.dwellMs = 140, .lingerMs = 320, .slack = 6.0});
    QCOMPARE(policy.pointerMoved(OnPanel, window(), 1000), 140);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Arming);
    QVERIFY(!policy.shown());
    // More motion inside the zone does not push the deadline back.
    QCOMPARE(policy.pointerMoved(OnPanel + QPointF(30, 2), window(), 1100), 40);
    QCOMPARE(policy.expire(1100), 40);
    QVERIFY(!policy.shown());
    QCOMPARE(policy.expire(1140), TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Shown);
    QCOMPARE(policy.shown(), std::optional(window()));
}

void TitleRevealPolicyTests::aPointerThatOnlyCrossesTheTopShowsNothing()
{
    TitleRevealPolicy policy;
    QVERIFY(policy.pointerMoved(OnPanel, window(), 0) > 0);
    // Gone again before the dwell ran out: on to the application's own top row.
    QCOMPARE(policy.pointerMoved(InContent, std::nullopt, 60), TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Hidden);
    QCOMPARE(policy.expire(500), TitleRevealPolicy::NoDeadline);
    QVERIFY(!policy.shown());
}

void TitleRevealPolicyTests::theBarStaysWhileThePointerIsOnItAndLingersAfterwards()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    QCOMPARE(policy.pointerMoved(OnPanel, window(), 0), 100);
    QCOMPARE(policy.expire(100), TitleRevealPolicy::NoDeadline);
    // From the panel down onto the bar itself, and a few rows of slack below.
    QCOMPARE(policy.pointerMoved(OnBar, std::nullopt, 150), TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.pointerMoved(QPointF(400, 64), std::nullopt, 160),
             TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Shown);
    // Past the slack the linger starts and keeps its first deadline.
    QCOMPARE(policy.pointerMoved(QPointF(400, 70), std::nullopt, 200), 300);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Lingering);
    QVERIFY(policy.shown());
    QCOMPARE(policy.pointerMoved(InContent, std::nullopt, 400), 100);
    QCOMPARE(policy.expire(499), 1);
    QVERIFY(policy.shown());
    QCOMPARE(policy.expire(500), TitleRevealPolicy::NoDeadline);
    QVERIFY(!policy.shown());
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Hidden);
}

void TitleRevealPolicyTests::comingBackDuringTheLingerKeepsTheBar()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    static_cast<void>(policy.pointerMoved(OnPanel, window(), 0));
    static_cast<void>(policy.expire(100));
    QVERIFY(policy.pointerMoved(InContent, std::nullopt, 200) > 0);
    QCOMPARE(policy.pointerMoved(OnBar, std::nullopt, 300), TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Shown);
    // The abandoned linger deadline no longer hides anything.
    QCOMPARE(policy.expire(600), TitleRevealPolicy::NoDeadline);
    QVERIFY(policy.shown());
}

void TitleRevealPolicyTests::aPressElsewhereDismissesTheBarAtOnce()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    static_cast<void>(policy.pointerMoved(OnPanel, window(), 0));
    static_cast<void>(policy.expire(100));
    // A press on the bar or in its trigger zone is the bar's own business.
    policy.pointerPressed(OnBar);
    policy.pointerPressed(OnPanel);
    QVERIFY(policy.shown());
    policy.pointerPressed(InContent);
    QVERIFY(!policy.shown());
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Hidden);
}

void TitleRevealPolicyTests::aHeldPressKeepsTheBarWhereverThePointerGoes()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    static_cast<void>(policy.pointerMoved(OnPanel, window(), 0));
    static_cast<void>(policy.expire(100));
    policy.setHeld(true, 200);
    // Dragging the title away, or pressing with the button still down.
    QCOMPARE(policy.pointerMoved(InContent, std::nullopt, 250), TitleRevealPolicy::NoDeadline);
    policy.pointerPressed(InContent);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Shown);
    // Released away from the bar: the usual linger, then gone.
    policy.setHeld(false, 400);
    QCOMPARE(policy.phase(), TitleRevealPolicy::Phase::Lingering);
    QCOMPARE(policy.expire(400), 300);
    QCOMPARE(policy.expire(700), TitleRevealPolicy::NoDeadline);
    QVERIFY(!policy.shown());
}

void TitleRevealPolicyTests::aNewCandidateRestartsTheDwell()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    QCOMPARE(policy.pointerMoved(OnPanel, window(QStringLiteral("w1")), 0), 100);
    // Another output's maximized window took over the pointer mid-dwell.
    QCOMPARE(policy.pointerMoved(OnPanel, window(QStringLiteral("w2")), 80), 100);
    QCOMPARE(policy.expire(100), 80);
    QVERIFY(!policy.shown());
    QCOMPARE(policy.expire(180), TitleRevealPolicy::NoDeadline);
    QCOMPARE(policy.shown()->id, QStringLiteral("w2"));
}

void TitleRevealPolicyTests::theShownBarFollowsItsOwnMovedRectangles()
{
    TitleRevealPolicy policy({.dwellMs = 100, .lingerMs = 300, .slack = 6.0});
    static_cast<void>(policy.pointerMoved(OnPanel, window(), 0));
    static_cast<void>(policy.expire(100));
    // An auto-hidden panel slid in: the bar now sits 40 px lower.
    auto moved = window();
    moved.band.translate(0, 40);
    moved.triggerZone.setHeight(moved.triggerZone.height() + 40);
    policy.updateShown(moved);
    QCOMPARE(policy.shown(), std::optional(moved));
    QCOMPARE(policy.pointerMoved(QPointF(400, 90), std::nullopt, 200),
             TitleRevealPolicy::NoDeadline);
    // Another target's rectangles never replace the shown one.
    auto other = window(QStringLiteral("w2"));
    other.band.translate(0, 400);
    policy.updateShown(other);
    QCOMPARE(policy.shown(), std::optional(moved));
    policy.reset();
    QVERIFY(!policy.shown());
}

QTEST_APPLESS_MAIN(TitleRevealPolicyTests)

#include "tst_titlerevealpolicy.moc"

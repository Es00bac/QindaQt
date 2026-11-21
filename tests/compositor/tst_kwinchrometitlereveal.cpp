// SPDX-License-Identifier: GPL-3.0-or-later
//
// A maximized container's auto-hidden title row (ADR-0463): the chrome
// manager addresses the row where it is painted, never where its published
// plan geometry lies, and hands the same placement to the overlay.

#include "kwinchromemanager_testfixture.h"

#include <QtTest>

using namespace QindaQt;
using namespace QindaQt::Compositor::KWinIntegration;
using namespace QindaQt::Compositor::KWinIntegration::Test;

namespace {

const QString Alpha = QStringLiteral("container-alpha");
// The rows the shared title row and its border reserve (1 + 28).
constexpr qreal Rows = 29.0;
// A container maximized into a 1000x700 work area at the origin with its
// title row hidden: the outer frame starts `Rows` above the area.
const QRectF HiddenFrame(0.0, -Rows, 1000.0, 700.0 + Rows);

struct Scene final
{
    FakeOverlayFactory factory;
    KWinChromeManager manager{factory};
    HybridChrome::ChromeRenderPlan plan;

    Scene()
    {
        const auto container = makeContainer(QStringLiteral("alpha"));
        const auto topology = makeTopology({container}, 1);
        plan = makePlan(container,
                        HybridChrome::ChromeStyle::standard(HybridChrome::ButtonSide::Right),
                        HiddenFrame);
        KWinChromeManager::ChromePlanMap plans;
        plans.insert(Alpha, plan);
        QString error;
        if (!manager.updateFromSnapshot(topology, plans, {}, &error)) {
            qFatal("title reveal fixture failed: %s", qPrintable(error));
        }
    }
};

QPointF dropped(const QRectF &rect, qreal rows = Rows)
{
    return rect.center() + QPointF(0.0, rows);
}

} // namespace

class KWinChromeTitleRevealTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void mapsPositionsOnlyForAnAutoHiddenRow();
    void aHiddenRowIsNotAddressableWhereItsPlanLies();
    void aDroppedRowIsAddressedWhereItIsPainted();
    void aPartlyDroppedRowIsAddressedByItsVisibleRows();
    void endingAutoHideForgetsTheProgressAndRestoresPlanInput();
    void theOverlayReceivesEveryPlacementOnce();
};

void KWinChromeTitleRevealTests::mapsPositionsOnlyForAnAutoHiddenRow()
{
    Scene scene;
    const QPointF onRow = scene.plan.outerTitleDragRect.center();
    QCOMPARE(chromeTitleRevealPlanPosition(scene.plan, {}, onRow), std::optional(onRow));
    QVERIFY(!chromeTitleRevealBand(scene.plan, {}).isValid());

    const ChromeTitleReveal hidden{.hiddenOffset = Rows, .progress = 0.0};
    QCOMPARE(chromeTitleRevealBand(scene.plan, hidden), QRectF(0.0, 0.0, 1000.0, Rows));
    QVERIFY(!chromeTitleRevealPlanPosition(scene.plan, hidden, onRow));
    // Nothing has dropped: the content's own first rows stay the content's.
    QCOMPARE(chromeTitleRevealPlanPosition(scene.plan, hidden, QPointF(500.0, 5.0)),
             std::optional(QPointF(500.0, 5.0)));

    const ChromeTitleReveal shown{.hiddenOffset = Rows, .progress = 1.0};
    QCOMPARE(chromeTitleRevealPlanPosition(scene.plan, shown, QPointF(500.0, 5.0)),
             std::optional(QPointF(500.0, 5.0 - Rows)));
    QCOMPARE(chromeTitleRevealPlanPosition(scene.plan, shown, QPointF(500.0, Rows)),
             std::optional(QPointF(500.0, Rows)));
    // Beside the frame nothing is mapped, whatever the row.
    QCOMPARE(chromeTitleRevealPlanPosition(scene.plan, shown, QPointF(1200.0, 5.0)),
             std::optional(QPointF(1200.0, 5.0)));
}

void KWinChromeTitleRevealTests::aHiddenRowIsNotAddressableWhereItsPlanLies()
{
    Scene scene;
    const QPointF button = scene.plan.buttons.constFirst().rect.center();
    const QPointF title = scene.plan.outerTitleDragRect.center();
    // Without the option the row is ordinary chrome above the content.
    QVERIFY(scene.manager.windowActionAt(button));
    QVERIFY(scene.manager.hitTestChrome(title).isValid());

    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    QCOMPARE(scene.manager.titleRevealBand(Alpha), QRectF(0.0, 0.0, 1000.0, Rows));
    // The plan rows are under a panel, on another output or off screen.
    QVERIFY(!scene.manager.windowActionAt(button));
    QVERIFY(!scene.manager.hitTestChrome(title).isValid());
    QVERIFY(!scene.manager.pointerTargetAt(title));
    // And while hidden the row takes nothing from the content either.
    QVERIFY(!scene.manager.windowActionAt(dropped(scene.plan.buttons.constFirst().rect)));
    const auto content = scene.manager.pointerTargetAt(QPointF(500.0, 5.0));
    QVERIFY(content);
    QCOMPARE(content->target.kind, HybridChrome::HitKind::Client);
}

void KWinChromeTitleRevealTests::aDroppedRowIsAddressedWhereItIsPainted()
{
    Scene scene;
    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    scene.manager.setTitleRevealProgress(Alpha, 1.0);

    const auto &first = scene.plan.buttons.constFirst();
    const auto action = scene.manager.windowActionAt(dropped(first.rect));
    QVERIFY(action);
    QCOMPARE(action->containerId, Alpha);
    QCOMPARE(action->action, first.action);
    QCOMPARE(scene.manager.hitTestChrome(dropped(scene.plan.outerTitleDragRect)),
             HybridInput::HitTarget({HybridInput::HitKind::OuterTitle, Alpha, {}, {}}));
    const auto tab = scene.manager.pointerTargetAt(dropped(scene.plan.tabs[1].rect));
    QVERIFY(tab);
    QCOMPARE(tab->target.kind, HybridChrome::HitKind::Tab);
    QCOMPARE(tab->target.stableId, scene.plan.tabs[1].tabId);
    // The plan location above the content stays dead while the row is down.
    QVERIFY(!scene.manager.windowActionAt(first.rect.center()));
    // Below the dropped row the members are themselves again.
    const auto member = scene.manager.pointerTargetAt(
        scene.plan.members[0].titleDragRect.center());
    QVERIFY(member);
    QCOMPARE(member->target.kind, HybridChrome::HitKind::MemberTitleDrag);

    QSignalSpy requested(&scene.manager, &KWinChromeManager::windowActionRequested);
    QVERIFY(scene.manager.requestWindowActionAt(dropped(first.rect)));
    QCOMPARE(requested.size(), 1);
}

void KWinChromeTitleRevealTests::aPartlyDroppedRowIsAddressedByItsVisibleRows()
{
    Scene scene;
    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    scene.manager.setTitleRevealProgress(Alpha, 0.5);
    // Half the row shows: its lower half, in the content's first 14.5 rows.
    const qreal x = scene.plan.outerTitleDragRect.center().x();
    QCOMPARE(scene.manager.hitTestChrome(QPointF(x, 5.0)),
             HybridInput::HitTarget({HybridInput::HitKind::OuterTitle, Alpha, {}, {}}));
    const auto below = scene.manager.pointerTargetAt(QPointF(x, 20.0));
    QVERIFY(below);
    QCOMPARE(below->target.kind, HybridChrome::HitKind::Client);
}

void KWinChromeTitleRevealTests::endingAutoHideForgetsTheProgressAndRestoresPlanInput()
{
    Scene scene;
    // Progress means nothing for a row that is not auto-hidden.
    scene.manager.setTitleRevealProgress(Alpha, 1.0);
    QCOMPARE(scene.manager.titleReveal(Alpha), ChromeTitleReveal{});

    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    scene.manager.setTitleRevealProgress(Alpha, 1.0);
    QCOMPARE(scene.manager.titleReveal(Alpha),
             (ChromeTitleReveal{.hiddenOffset = Rows, .progress = 1.0}));
    scene.manager.setTitleHiddenOffset(Alpha, 0.0);
    QCOMPARE(scene.manager.titleReveal(Alpha), ChromeTitleReveal{});
    QVERIFY(!scene.manager.titleRevealBand(Alpha).isValid());
    QVERIFY(scene.manager.windowActionAt(scene.plan.buttons.constFirst().rect.center()));

    // An unknown container is ignored rather than created.
    scene.manager.setTitleHiddenOffset(QStringLiteral("container-none"), Rows);
    QCOMPARE(scene.manager.titleReveal(QStringLiteral("container-none")), ChromeTitleReveal{});
}

void KWinChromeTitleRevealTests::theOverlayReceivesEveryPlacementOnce()
{
    Scene scene;
    const auto record = scene.factory.records.value(Alpha);
    QCOMPARE(record->revealCount, 0);
    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    scene.manager.setTitleHiddenOffset(Alpha, Rows);
    QCOMPARE(record->revealCount, 1);
    scene.manager.setTitleRevealProgress(Alpha, 0.25);
    scene.manager.setTitleRevealProgress(Alpha, 0.25);
    QCOMPARE(record->revealCount, 2);
    QCOMPARE(record->reveal, (ChromeTitleReveal{.hiddenOffset = Rows, .progress = 0.25}));
    QCOMPARE(record->reveal.shownRows(), Rows * 0.25);
}

QTEST_MAIN(KWinChromeTitleRevealTests)

#include "tst_kwinchrometitlereveal.moc"

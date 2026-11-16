// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/shell_layout/panel_layout_solver.h"
#include "qindaqt/shell_layout/panel_text_growth.h"

#include <QtTest>

#include <limits>

using namespace QindaQt;

namespace {

Profiles::PanelSpec panel(int thickness, Profiles::Edge edge = Profiles::Edge::Top)
{
    Profiles::PanelSpec result;
    result.id = QStringLiteral("p");
    result.edge = edge;
    result.alignment = Profiles::Alignment::Fill;
    result.length = 1.0;
    result.thickness = thickness;
    return result;
}

} // namespace

class PanelTextGrowthTest : public QObject {
    Q_OBJECT

private slots:
    void factorIsIdentityAtDefaultAndBelow()
    {
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(10.0, 1.0), 1.0);
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(8.0, 1.0), 1.0);
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(10.0, 0.5), 1.0);
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(
                     std::numeric_limits<double>::quiet_NaN(), 1.0), 1.0);
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(-4.0, 1.0), 1.0);
    }

    void factorFollowsBodySize()
    {
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(12.0, 1.0), 1.2);
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(15.0, 1.0), 1.5);
        // textScale multiplies in exactly as Tokens.type.body does.
        QCOMPARE(ShellLayout::PanelTextGrowth::factor(10.0, 1.5), 1.5);
    }

    void effectiveThicknessOfA28PixelPanel_data()
    {
        QTest::addColumn<double>("pointSize");
        QTest::addColumn<int>("expected");
        QTest::newRow("10 pt") << 10.0 << 28;
        QTest::newRow("12 pt") << 12.0 << 34;
        QTest::newRow("15 pt") << 15.0 << 42;
    }

    void effectiveThicknessOfA28PixelPanel()
    {
        QFETCH(double, pointSize);
        QFETCH(int, expected);
        const double growth = ShellLayout::PanelTextGrowth::factor(pointSize, 1.0);
        QCOMPARE(ShellLayout::PanelTextGrowth::effectiveThickness(28, growth), expected);

        // The solved surface and the work-area reservation use that value.
        const auto layout = ShellLayout::PanelLayoutSolver::solve(
            ShellLayout::PanelTextGrowth::apply({panel(28)}, growth),
            {{QStringLiteral("o"), QRect(0, 0, 1920, 1080), 1.0}});
        QVERIFY(layout.ok());
        QCOMPARE(layout.surfaces.constFirst().geometry.height(), expected);
        QCOMPARE(layout.outputs.constFirst().workArea.top(), expected);
    }

    void ledgerAndRosterShareTheEffectiveDepths_data()
    {
        QTest::addColumn<double>("pointSize");
        QTest::addColumn<int>("ledger");
        QTest::addColumn<int>("roster");
        QTest::newRow("10 pt") << 10.0 << 28 << 48;
        QTest::newRow("12 pt") << 12.0 << 34 << 58;
        QTest::newRow("15 pt") << 15.0 << 42 << 72;
    }

    // ADR-0458: the Qind Qompany Ledger (top, 28) and Roster (left, 48) are
    // solved at their EFFECTIVE depths. The roster takes the lane below the
    // ledger using the ledger's grown depth, so nothing of the ledger lies
    // under the roster at any text size, and the reserved work area starts at
    // the roster's grown thickness.
    void ledgerAndRosterShareTheEffectiveDepths()
    {
        QFETCH(double, pointSize);
        QFETCH(int, ledger);
        QFETCH(int, roster);
        Profiles::PanelSpec top = panel(28, Profiles::Edge::Top);
        top.id = QStringLiteral("issue-ledger");
        Profiles::PanelSpec left = panel(48, Profiles::Edge::Left);
        left.id = QStringLiteral("issue-roster");
        const double growth = ShellLayout::PanelTextGrowth::factor(pointSize, 1.0);
        const auto layout = ShellLayout::PanelLayoutSolver::solve(
            ShellLayout::PanelTextGrowth::apply({top, left}, growth),
            {{QStringLiteral("o"), QRect(0, 0, 1920, 1080), 1.0}});
        QVERIFY(layout.ok());
        QRect ledgerRect;
        QRect rosterRect;
        for (const auto &surface : layout.surfaces) {
            (surface.panelId == QLatin1String("issue-ledger") ? ledgerRect : rosterRect) =
                surface.geometry;
        }
        QCOMPARE(ledgerRect.height(), ledger);
        QCOMPARE(rosterRect.width(), roster);
        QCOMPARE(rosterRect.left(), 0);
        QCOMPARE(rosterRect.top(), ledger);
        QVERIFY(!ledgerRect.intersects(rosterRect));
        QCOMPARE(layout.outputs.constFirst().workArea.left(), roster);
        QCOMPARE(layout.outputs.constFirst().workArea.top(), ledger);
    }

    void effectiveThicknessStaysInsideTheSchemaRange()
    {
        QCOMPARE(ShellLayout::PanelTextGrowth::effectiveThickness(180, 3.0), 192);
        QCOMPARE(ShellLayout::PanelTextGrowth::effectiveThickness(28, 1.0), 28);
        QCOMPARE(ShellLayout::PanelTextGrowth::effectiveThickness(28, 0.5), 28);
        QVERIFY(ShellLayout::PanelTextGrowth::effectiveThickness(
                    20, std::numeric_limits<double>::infinity()) == 20);
    }

    void applyLeavesTheAuthoredPanelsUntouched()
    {
        const QVector<Profiles::PanelSpec> authored{panel(28)};
        const auto grown = ShellLayout::PanelTextGrowth::apply(authored, 1.5);
        QCOMPARE(grown.constFirst().thickness, 42);
        QCOMPARE(authored.constFirst().thickness, 28);
    }
};

QTEST_APPLESS_MAIN(PanelTextGrowthTest)
#include "tst_panel_text_growth.moc"

// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/shell_surface/notification_surface_layout.h"

#include <QtTest>

using namespace QindaQt;

class NotificationSurfaceLayoutTests final : public QObject {
    Q_OBJECT

private slots:
    void preservesPreferredSizesAcrossReferenceOutputs_data();
    void preservesPreferredSizesAcrossReferenceOutputs();
    void clampsToHighDpiLogicalGeometry();
    void plansHeaderOnlyFeedbackWithoutPopups();
    void growsWithTextSize();
    void rejectsOutputsThatCannotPresentUsableControls();
};

void NotificationSurfaceLayoutTests::
    preservesPreferredSizesAcrossReferenceOutputs_data()
{
    QTest::addColumn<QSize>("logicalSize");
    QTest::newRow("1080p") << QSize(1'920, 1'080);
    QTest::newRow("wuxga") << QSize(1'920, 1'200);
    QTest::newRow("1440p") << QSize(2'560, 1'440);
}

void NotificationSurfaceLayoutTests::
    preservesPreferredSizesAcrossReferenceOutputs()
{
    QFETCH(QSize, logicalSize);
    const auto result = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        logicalSize, {0, 16, 16, 0}, {0, 16, 16, 0}, 3);
    QVERIFY2(result.ok(), qPrintable(result.error));
    QCOMPARE(result.layout->popupSize, QSize(400, 476));
    QCOMPARE(result.layout->centerSize, QSize(440, 640));
    QCOMPARE(result.layout->visiblePopupCount, 3);
}

void NotificationSurfaceLayoutTests::clampsToHighDpiLogicalGeometry()
{
    // A 1920x1080 mode at 200% scaling is 960x540 logical pixels to Qt.
    const auto result = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {960, 540}, {0, 16, 16, 0}, {0, 16, 16, 0}, 8);
    QVERIFY2(result.ok(), qPrintable(result.error));
    QCOMPARE(result.layout->popupSize, QSize(400, 476));
    QCOMPARE(result.layout->centerSize, QSize(440, 524));
    QCOMPARE(result.layout->visiblePopupCount, 3);

    const auto compact = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {400, 300}, {0, 16, 16, 0}, {0, 16, 16, 0}, 3);
    QVERIFY2(compact.ok(), qPrintable(compact.error));
    QCOMPARE(compact.layout->popupSize, QSize(384, 284));
    QCOMPARE(compact.layout->centerSize, QSize(384, 284));
}

void NotificationSurfaceLayoutTests::growsWithTextSize()
{
    // ADR-0458: 15 pt is a 1.5 growth; the default (1.0) is the identity.
    const auto grown = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {1'920, 1'080}, {0, 16, 16, 0}, {0, 16, 16, 0}, 3, 1.5);
    QVERIFY2(grown.ok(), qPrintable(grown.error));
    QCOMPARE(grown.layout->popupSize, QSize(600, 57 + 3 * 219));
    QCOMPARE(grown.layout->centerSize, QSize(660, 960));
    const auto neutral = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {1'920, 1'080}, {0, 16, 16, 0}, {0, 16, 16, 0}, 3, 1.0);
    QCOMPARE(neutral.layout->popupSize, QSize(400, 476));
    // Never larger than the output allows.
    const auto clamped = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {960, 540}, {0, 16, 16, 0}, {0, 16, 16, 0}, 3, 3.0);
    QVERIFY2(clamped.ok() || !clamped.error.isEmpty(), "plan must answer");
    if (clamped.ok()) {
        QVERIFY(clamped.layout->popupSize.width() <= 960);
        QVERIFY(clamped.layout->popupSize.height() <= 540 - 16);
    }
}

void NotificationSurfaceLayoutTests::plansHeaderOnlyFeedbackWithoutPopups()
{
    const auto result = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {1'920, 1'080}, {0, 16, 16, 0}, {0, 16, 16, 0}, 0);
    QVERIFY2(result.ok(), qPrintable(result.error));
    QCOMPARE(result.layout->popupSize, QSize(400, 38));
    QCOMPARE(result.layout->centerSize, QSize(440, 640));
    QCOMPARE(result.layout->visiblePopupCount, 0);
}

void NotificationSurfaceLayoutTests::
    rejectsOutputsThatCannotPresentUsableControls()
{
    const auto result = ShellSurface::NotificationSurfaceLayoutPlanner::plan(
        {240, 220}, {0, 16, 16, 0}, {0, 16, 16, 0}, 1);
    QVERIFY(!result.ok());
    QVERIFY(!result.error.isEmpty());

    // The center header now carries title, DND, history, and close controls.
    // A width that remains valid for popup cards must still fail when those
    // center controls cannot retain distinct hit/focus targets.
    const auto narrowCenter =
        ShellSurface::NotificationSurfaceLayoutPlanner::plan(
            {360, 480}, {0, 16, 16, 0}, {0, 16, 16, 0}, 0);
    QVERIFY(!narrowCenter.ok());
    QVERIFY(!narrowCenter.error.isEmpty());
}

QTEST_GUILESS_MAIN(NotificationSurfaceLayoutTests)

#include "tst_notification_surface_layout.moc"

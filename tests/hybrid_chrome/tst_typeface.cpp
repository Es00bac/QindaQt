// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/hybrid_chrome/chromeiconchip.h"
#include "qindaqt/hybrid_chrome/chromelayoutengine.h"
#include "qindaqt/hybrid_chrome/chromerenderer.h"
#include "qindaqt/hybrid_chrome/chromeshadedbadge.h"
#include "qindaqt/hybrid_chrome/chromesplitdeck.h"
#include "qindaqt/hybrid_chrome/chrometypeface.h"

#include "testfixtures.h"

#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QTest>

// ADR-0457: container chrome text follows the published interface typeface.
using namespace QindaQt::HybridChrome;

namespace {

ChromeTypeface typeface(qreal points)
{
    return {QStringLiteral("DejaVu Sans"), points};
}

// Rows of the title tab that contain ink of the container name.
int inkHeight(const ChromeRenderPlan &plan, const ChromeTypeface &face)
{
    QImage image(qCeil(plan.outerFrame.width()), qCeil(plan.outerFrame.height()),
                 QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.translate(-plan.outerFrame.topLeft());
    ChromeRenderer::paint(painter, plan, {});
    painter.end();
    Q_UNUSED(face)
    const QRectF label = plan.titleLabelRect.translated(-plan.outerFrame.topLeft());
    int top = -1;
    int bottom = -1;
    const QColor ink = plan.style.palette.text;
    for (int y = qFloor(label.top()); y < qCeil(label.bottom()); ++y) {
        for (int x = qFloor(label.left()) + 6; x < qCeil(label.right()) - 6; ++x) {
            const QColor pixel = image.pixelColor(x, y);
            const bool inked = qAbs(pixel.red() - ink.red()) < 60
                && qAbs(pixel.green() - ink.green()) < 60 && qAbs(pixel.blue() - ink.blue()) < 60
                && pixel.alpha() > 200;
            if (inked) {
                top = top < 0 ? y : top;
                bottom = y;
            }
        }
    }
    return top < 0 ? 0 : bottom - top + 1;
}

} // namespace

class TypefaceTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void unsetTypefaceIsTheApplicationDefaultFont();
    void titleAndBadgeFontsFollowTheTypeface();
    void titleTabIsMeasuredAndPaintedInThePublishedFont();
    void iconChipLabelGrowsWithTheTypeface();
    void fittedTypefaceNeverExceedsTheRow();
};

void TypefaceTests::fittedTypefaceNeverExceedsTheRow()
{
    constexpr qreal limit = 22.0;
    // At the shipped size the row already fits, so nothing changes.
    QCOMPARE(typeface(10.0).fittedTo(limit), typeface(10.0));
    // A larger size is shrunk until its line height fits the row.
    for (const qreal points : {16.0, 24.0, 40.0}) {
        const auto fitted = typeface(points).fittedTo(limit);
        QVERIFY(fitted.pointSize < points);
        QVERIFY(QFontMetricsF(fitted.font()).height() <= limit + 1.0);
    }
    QVERIFY(!ChromeTypeface{}.fittedTo(limit).isSet());
}

void TypefaceTests::unsetTypefaceIsTheApplicationDefaultFont()
{
    QVERIFY(!ChromeTypeface{}.isSet());
    QCOMPARE(ChromeSplitDeck::titleFont(), QFont());
    QCOMPARE(ChromeSplitDeck::titleFont(ChromeTypeface{}), QFont());
    QCOMPARE(ChromeShadedBadge::labelFont(), QFont());
    QCOMPARE(ChromeStyle::qindaMacOS({}).typeface, ChromeTypeface{});
}

void TypefaceTests::titleAndBadgeFontsFollowTheTypeface()
{
    for (const qreal points : {10.0, 13.0, 24.0}) {
        const auto face = typeface(points);
        QCOMPARE(ChromeSplitDeck::titleFont(face).pointSizeF(), points);
        QCOMPARE(ChromeSplitDeck::titleFont(face).family(), QStringLiteral("DejaVu Sans"));
        QCOMPARE(ChromeShadedBadge::labelFont(face).pointSizeF(), points);
    }
    const QFontMetricsF small(ChromeSplitDeck::titleFont(typeface(10.0)));
    const QFontMetricsF large(ChromeSplitDeck::titleFont(typeface(24.0)));
    QVERIFY(large.height() > small.height());
    QVERIFY(ChromeSplitDeck::titleTextWidth(QStringLiteral("Workbench"), large)
            > ChromeSplitDeck::titleTextWidth(QStringLiteral("Workbench"), small));
}

void TypefaceTests::titleTabIsMeasuredAndPaintedInThePublishedFont()
{
    // The same request painted under two typefaces: the larger one draws
    // taller ink, so the renderer really used the published font rather than
    // the painter's default.
    int previous = 0;
    for (const qreal points : {9.0, 14.0}) {
        auto request = TestFixtures::baseRequest();
        request.style.titleLayout = ContainerTitleLayout::SplitDeck;
        request.style.typeface = typeface(points);
        request.containerTitle = QStringLiteral("Hxh");
        request.containerTitleWidth = ChromeSplitDeck::titleTextWidth(
            request.containerTitle,
            QFontMetricsF(ChromeSplitDeck::titleFont(request.style.typeface)));
        QString error;
        const auto plan = ChromeLayoutEngine::build(request, &error);
        QVERIFY2(plan.has_value(), qPrintable(error));
        const int ink = inkHeight(*plan, request.style.typeface);
        QVERIFY2(ink > previous, qPrintable(QString::number(points)));
        previous = ink;
    }
}

void TypefaceTests::iconChipLabelGrowsWithTheTypeface()
{
    qreal previousHeight = 0.0;
    for (const qreal points : {10.0, 20.0}) {
        IconChipRequest request;
        request.windowId = QStringLiteral("w");
        request.title = QStringLiteral("Terminal");
        request.anchor = QPointF(100.0, 100.0);
        request.bounds = QRectF(0.0, 0.0, 1000.0, 800.0);
        request.typeface = typeface(points);
        const auto plan = ChromeIconChip::layout(request);
        QVERIFY(plan.has_value());
        QCOMPARE(plan->typeface, request.typeface);
        QVERIFY(plan->labelRect.height() > previousHeight);
        previousHeight = plan->labelRect.height();
    }
}

QTEST_MAIN(TypefaceTests)
#include "tst_typeface.moc"

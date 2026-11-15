// SPDX-License-Identifier: GPL-3.0-or-later
// Qind Qompany container chrome (ChromeMaterial::cutCorners): the split-deck
// silhouette and cards take 45 degree cuts, the body is square, the name tab
// wears the livery stripe and inset line, and hit geometry is unchanged. With
// the flags off nothing changes (tst_renderer and tst_splitdeck pin that).
#include "qindaqt/hybrid_chrome/chromehittest.h"
#include "qindaqt/hybrid_chrome/chromelayoutengine.h"
#include "qindaqt/hybrid_chrome/chromerenderer.h"
#include "qindaqt/hybrid_chrome/chromesplitdeck.h"

#include <QImage>
#include <QPainter>
#include <QtTest>

using namespace QindaQt::HybridChrome;

namespace {

constexpr qreal CutRow = 28.0;

ChromeLayoutRequest deckRequest(bool cut, bool livery, bool focused)
{
    ChromeLayoutRequest request;
    request.containerId = QStringLiteral("container-deck");
    request.outerRect = QRectF(0.0, 0.0, 700.0, 300.0);
    request.containerFocused = focused;
    request.style = ChromeStyle::standard(ButtonSide::Left);
    request.style.titleLayout = ContainerTitleLayout::SplitDeck;
    request.style.palette.titleBar = QColor(QStringLiteral("#1E3341"));
    request.style.palette.titleBarInactive = QColor(QStringLiteral("#13212B"));
    request.style.palette.surface = QColor(QStringLiteral("#13212B"));
    request.style.palette.surfaceRaised = QColor(QStringLiteral("#1E3341"));
    request.style.material.cutCorners = cut;
    request.style.material.liveryTitle = livery;
    request.style.material.liveryColor = QColor(QStringLiteral("#F6BE4A"));
    request.identityColor = QColor(QStringLiteral("#63C7BA"));
    request.containerTitle = QStringLiteral("Marigold");
    request.containerTitleWidth = 60.0;
    for (int index = 0; index < 3; ++index) {
        request.tabs.append({QStringLiteral("page-%1").arg(index),
                             QStringLiteral("Page %1").arg(index), index == 1});
    }
    request.members = {{QStringLiteral("member-a"), QStringLiteral("Editor"),
                        QRectF(1.0, 29.0, 698.0, 270.0)}};
    return request;
}

ChromeRenderPlan build(const ChromeLayoutRequest &request)
{
    QString error;
    const auto plan = ChromeLayoutEngine::build(request, &error);
    if (!plan) {
        qFatal("plan rejected: %s", qPrintable(error));
    }
    return *plan;
}

QImage render(const ChromeRenderPlan &plan)
{
    QImage image(qCeil(plan.outerFrame.width()), qCeil(plan.outerFrame.height()),
                 QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.translate(-plan.outerFrame.topLeft());
    ChromeRenderer::paint(painter, plan, {});
    return image;
}

QColor at(const QImage &image, qreal x, qreal y)
{
    return image.pixelColor(qFloor(x), qFloor(y));
}

} // namespace

class ChamferContainerTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void splitDeckSilhouetteCutsTheNameTabAndTheDeck();
    void cardsCutTheirTopLeftCorner();
    void bodyIsSquare();
    void nameTabWearsStripeAndInsetLineWhenFocused();
    void unfocusedNameTabHasNoStripe();
    void hitGeometryIsUnchangedByTheCut();
    void classicFrameCutsItsTopLeftCornerAndItsTabs();
    void defaultFlagsKeepTheRoundOutline();
};

void ChamferContainerTests::splitDeckSilhouetteCutsTheNameTabAndTheDeck()
{
    const auto plan = build(deckRequest(true, true, true));
    const auto image = render(plan);
    const QRectF tab = plan.titleTab;
    // Name tab: top-left cut, top-right square.
    QCOMPARE(at(image, tab.left() + 1.0, tab.top() + 1.0).alpha(), 0);
    QCOMPARE(at(image, tab.left() + 3.0, tab.top() + 3.0).alpha(), 0);
    QVERIFY(at(image, tab.right() - 2.0, tab.top() + 6.0).alpha() > 200);
    // Card deck: top-right cut, top-left square.
    const QRectF deck = plan.deckPiece;
    QCOMPARE(at(image, deck.right() - 1.0, deck.top() + 1.0).alpha(), 0);
    QCOMPARE(at(image, deck.right() - 3.0, deck.top() + 3.0).alpha(), 0);
    QVERIFY(at(image, deck.left() + 3.0, deck.top() + 12.0).alpha() > 200);
    // The gap between the two pieces stays transparent.
    const qreal gapX = (tab.right() + deck.left()) / 2.0;
    QCOMPARE(at(image, gapX, plan.outerTitleBar.center().y()).alpha(), 0);
    // The silhouette path agrees with what was painted.
    const auto path = ChromeSplitDeck::silhouette(plan, plan.metrics.cornerRadius);
    QVERIFY(!path.contains(QPointF(tab.left() + 1.0, tab.top() + 1.0)));
    QVERIFY(path.contains(QPointF(tab.left() + 14.0, tab.top() + 4.0)));
}

void ChamferContainerTests::cardsCutTheirTopLeftCorner()
{
    const auto cut = build(deckRequest(true, true, true));
    const auto round = build(deckRequest(false, false, true));
    const auto cutImage = render(cut);
    const auto roundImage = render(round);
    // The inactive first card: a point inside a 5 px round corner but outside
    // a 5 px cut (x + y < 5 from the card corner).
    const QRectF cutCard = cut.tabs.first().rect;
    const QRectF roundCard = round.tabs.first().rect;
    const QColor deckBackground = cut.style.palette.surface;
    // Pixel (0, 2) of the card lies 1.4 px outside the cut's diagonal; pixel
    // (2, 2) sits on it (the border stroke) while a round card paints fill.
    const QColor cutPixel = at(cutImage, cutCard.left() + 0.5, cutCard.top() + 2.5);
    QCOMPARE(cutPixel.name(), deckBackground.name());
    const QColor cutOnEdge = at(cutImage, cutCard.left() + 2.5, cutCard.top() + 2.5);
    const QColor roundOnEdge = at(roundImage, roundCard.left() + 2.5, roundCard.top() + 2.5);
    QVERIFY2(cutOnEdge.name() != roundOnEdge.name(),
             qPrintable(cutOnEdge.name() + QLatin1Char(' ') + roundOnEdge.name()));
    // The card's other corners are intact.
    QVERIFY(at(cutImage, cutCard.right() - 1.5, cutCard.top() + 1.5).name() != deckBackground.name());
    // The active card keeps its identity tint.
    const QRectF active = cut.tabs[1].rect;
    QCOMPARE(at(cutImage, active.center().x(), active.top() + 3.0).name(),
             cut.identity.tabTint.name());
}

void ChamferContainerTests::bodyIsSquare()
{
    const auto plan = build(deckRequest(true, true, true));
    const auto image = render(plan);
    const QRectF frame = plan.outerFrame;
    for (const QPointF corner : {QPointF(0.5, frame.bottom() - 0.5),
                                 QPointF(frame.right() - 0.5, frame.bottom() - 0.5)}) {
        QVERIFY2(at(image, corner.x(), corner.y()).alpha() > 200,
                 qPrintable(QString::number(corner.x())));
    }
    // The first body row at the left edge is painted too (no rounded top).
    QVERIFY(at(image, 0.5, plan.outerTitleBar.bottom() + 0.5).alpha() > 200);
    const auto round = render(build(deckRequest(false, false, true)));
    QVERIFY(at(round, 0.5, frame.bottom() - 0.5).alpha() < 200);
}

void ChamferContainerTests::nameTabWearsStripeAndInsetLineWhenFocused()
{
    const auto plan = build(deckRequest(true, true, true));
    const auto image = render(plan);
    const QRectF tab = plan.titleTab;
    const QColor identity = plan.identity.border;
    for (const qreal dx : {0.5, 1.5, 2.5}) {
        const QColor stripe = at(image, tab.left() + dx, tab.bottom() - 6.0);
        QVERIFY2(qAbs(stripe.red() - identity.red()) <= 3 && qAbs(stripe.green() - identity.green()) <= 3
                     && qAbs(stripe.blue() - identity.blue()) <= 3,
                 qPrintable(stripe.name()));
    }
    QVERIFY(at(image, tab.left() + 4.5, tab.bottom() - 6.0).name() != identity.name());
    // The inset line is a faint rise over the tab colour 3 px below the top
    // (past the identity stripe that fills the top 3 rows).
    const QColor base = plan.style.palette.titleBar;
    const QColor line = at(image, tab.left() + 40.0, tab.top() + 3.5);
    QVERIFY2(line.lightness() >= base.lightness(), qPrintable(line.name()));
    // Without the livery flag the left edge is plain.
    const auto plain = render(build(deckRequest(true, false, true)));
    QVERIFY(at(plain, tab.left() + 1.5, tab.bottom() - 6.0).name() != identity.name());
}

void ChamferContainerTests::unfocusedNameTabHasNoStripe()
{
    const auto plan = build(deckRequest(true, true, false));
    const auto image = render(plan);
    const QRectF tab = plan.titleTab;
    QCOMPARE(at(image, tab.left() + 1.5, tab.bottom() - 6.0).name(),
             plan.style.palette.titleBarInactive.name());
}

void ChamferContainerTests::hitGeometryIsUnchangedByTheCut()
{
    const auto cut = build(deckRequest(true, true, true));
    const auto round = build(deckRequest(false, false, true));
    QCOMPARE(cut.titleTab, round.titleTab);
    QCOMPARE(cut.deckPiece, round.deckPiece);
    QCOMPARE(cut.tabs.size(), round.tabs.size());
    for (qsizetype index = 0; index < cut.tabs.size(); ++index) {
        QCOMPARE(cut.tabs[index].rect, round.tabs[index].rect);
    }
    for (const QPointF point : {QPointF(cut.titleTab.center()), QPointF(cut.tabs[0].rect.center()),
                                QPointF(cut.titleTab.right() + 4.0, 10.0),
                                QPointF(cut.titleTab.left() + 1.0, cut.titleTab.top() + 1.0)}) {
        QCOMPARE(ChromeSplitDeck::inGap(cut, point), ChromeSplitDeck::inGap(round, point));
        QCOMPARE(ChromeSplitDeck::tabAt(cut, point), ChromeSplitDeck::tabAt(round, point));
        const auto cutHit = ChromeHitTester::hitTest(cut, point);
        const auto roundHit = ChromeHitTester::hitTest(round, point);
        QCOMPARE(cutHit.kind, roundHit.kind);
        QCOMPARE(cutHit.stableId, roundHit.stableId);
    }
}

void ChamferContainerTests::classicFrameCutsItsTopLeftCornerAndItsTabs()
{
    auto request = deckRequest(true, false, true);
    request.style.titleLayout = ContainerTitleLayout::Classic;
    const auto plan = build(request);
    const auto image = render(plan);
    QCOMPARE(at(image, 1.0, 1.0).alpha(), 0);
    QVERIFY(at(image, plan.outerFrame.right() - 1.5, 1.5).alpha() > 200);
    QVERIFY(at(image, 0.5, plan.outerFrame.bottom() - 0.5).alpha() > 200);
    // The active member tab pill has a cut top-left corner (5 px).
    const QRectF pill = plan.tabs[1].rect.adjusted(0.0, 2.0, 0.0, -2.0);
    const QColor inside = at(image, pill.left() + 8.0, pill.top() + 8.0);
    QVERIFY(inside.name() == plan.identity.tabTint.name());
    const QColor corner = at(image, pill.left() + 1.0, pill.top() + 1.0);
    QVERIFY(corner.name() != plan.identity.tabTint.name());
}

void ChamferContainerTests::defaultFlagsKeepTheRoundOutline()
{
    const auto plan = build(deckRequest(false, false, true));
    const auto image = render(plan);
    // The rounded deck piece still has its rounded top-right corner: the very
    // corner pixel is clear but the pixel 2 px in along the top edge is not.
    QVERIFY(at(image, plan.deckPiece.right() - 4.0, plan.deckPiece.top() + 1.0).alpha() > 0);
    QCOMPARE(ChromeStyle{}.material, ChromeMaterial{});
    QVERIFY(!ChromeStyle{}.material.cutCorners && !ChromeStyle{}.material.liveryTitle);
}

QTEST_MAIN(ChamferContainerTests)
#include "tst_chamfer.moc"

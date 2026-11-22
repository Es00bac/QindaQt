// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0464: a container title row dropped down from the top of the screen
// over a maximized container's content (ADR-0463) is the attached row turned
// upside down, and nothing is painted below it.
#include "testfixtures.h"

#include "qindaqt/hybrid_chrome/chromelayoutengine.h"
#include "qindaqt/hybrid_chrome/chromerenderer.h"

#include <QImage>
#include <QPainter>
#include <QtTest>

using namespace QindaQt::HybridChrome;
using namespace QindaQt::HybridChrome::TestFixtures;

namespace {

constexpr auto Dropped = ChromeTitleRowPlacement::DroppedFromTop;

ChromeRenderPlan build(const ChromeLayoutRequest &request)
{
    QString error;
    const auto plan = ChromeLayoutEngine::build(request, &error);
    if (!plan) {
        qFatal("dropped-row plan rejected: %s", qPrintable(error));
    }
    return *plan;
}

// Plans sit at the origin, so a logical point is its pixel at ratio 1.
QImage render(const ChromeRenderPlan &plan,
              ChromeTitleRowPlacement placement = ChromeTitleRowPlacement::Attached)
{
    QImage image(qCeil(plan.outerFrame.width()), qCeil(plan.outerFrame.height()),
                 QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    ChromeRenderer::paint(painter, plan, {}, placement);
    return image;
}

int alphaAt(const QImage &image, const QPointF &point)
{
    return image.pixelColor(qFloor(point.x()), qFloor(point.y())).alpha();
}

// The first painted pixel at or below `fromRow`, or an empty string.
QString paintedBelow(const QImage &image, int fromRow)
{
    for (int y = fromRow; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).alpha() != 0) {
                return QStringLiteral("painted below the dropped row at %1,%2").arg(x).arg(y);
            }
        }
    }
    return {};
}

ChromeLayoutRequest focusedRequest()
{
    auto request = baseRequest();
    request.containerFocused = true;
    return request;
}

ChromeLayoutRequest splitDeckRequest()
{
    auto request = focusedRequest();
    request.style = ChromeStyle::standard(ButtonSide::Left);
    request.style.titleLayout = ContainerTitleLayout::SplitDeck;
    request.style.palette.titleBar = QColor(QStringLiteral("#F6C02B"));
    request.style.palette.titleBarInactive = QColor(QStringLiteral("#DDD8CB"));
    request.containerTitle = QStringLiteral("Container");
    request.containerTitleIsGenerated = true;
    request.containerTitleWidth = 64.0;
    return request;
}

} // namespace

class DroppedRowTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void splitDeckHangsFromATopRailAndPaintsNothingBelow();
    void classicRowFlipsItsCornersAndLeavesMembersAlone();
    void rolledUpStripIgnoresThePlacement();
};

void DroppedRowTests::splitDeckHangsFromATopRailAndPaintsNothingBelow()
{
    // The edge that crossed the gap moves from the body's top to a rail along
    // the top, and the pieces' rounded corners face down.
    const auto plan = build(splitDeckRequest());
    QVERIFY(plan.titleTab.isValid() && plan.deckPiece.isValid());
    const auto attached = render(plan);
    const auto dropped = render(plan, Dropped);
    const QRectF frame = plan.outerFrame;
    const qreal rowBottom = plan.outerTitleBar.bottom();
    const qreal gapX = (plan.titleTab.right() + plan.deckPiece.left()) / 2.0;

    QVERIFY(alphaAt(attached, {gapX, rowBottom + 0.5}) > 0);
    QCOMPARE(alphaAt(attached, {gapX, frame.top() + 0.5}), 0);
    QCOMPARE(alphaAt(dropped, {gapX, frame.top() + 0.5}), 255);
    QCOMPARE(alphaAt(dropped, {gapX, rowBottom - 1.5}), 0);
    const QString below = paintedBelow(dropped, qCeil(rowBottom));
    QVERIFY2(below.isEmpty(), qPrintable(below));

    const QPointF tabTopLeft(plan.titleTab.left() + 0.5, frame.top() + 0.5);
    QCOMPARE(alphaAt(attached, tabTopLeft), 0);
    QCOMPARE(alphaAt(dropped, tabTopLeft), 255);
    QCOMPARE(alphaAt(dropped, {plan.titleTab.left() + 0.5, rowBottom - 0.5}), 0);
    QCOMPARE(alphaAt(dropped, {plan.deckPiece.right() - 0.5, rowBottom - 0.5}), 0);
    // Only the outline flips; the row's content keeps its plan geometry.
    const QPoint tabFill(qFloor(plan.titleTab.center().x()),
                         qFloor(plan.outerTitleBar.center().y()));
    QCOMPARE(dropped.pixelColor(tabFill), attached.pixelColor(tabFill));
}

void DroppedRowTests::classicRowFlipsItsCornersAndLeavesMembersAlone()
{
    // Members, their dividers and the focused-member cue belong to the body
    // the row has left, so none of them is painted.
    auto request = focusedRequest();
    const auto plan = build(request);
    request.members[0].focused = true;
    const auto memberFocusedPlan = build(request);
    QVERIFY(render(memberFocusedPlan) != render(plan));
    const auto dropped = render(plan, Dropped);
    QCOMPARE(render(memberFocusedPlan, Dropped), dropped);

    const int rowBottom = qCeil(plan.outerTitleBar.bottom());
    const QString below = paintedBelow(dropped, rowBottom);
    QVERIFY2(below.isEmpty(), qPrintable(below));
    QCOMPARE(render(plan).pixelColor(0, 0).alpha(), 0);
    QCOMPARE(dropped.pixelColor(0, 0).alpha(), 255);
    QCOMPARE(dropped.pixelColor(0, rowBottom - 1).alpha(), 0);
    QCOMPARE(dropped.pixelColor(dropped.width() - 1, rowBottom - 1).alpha(), 0);
}

void DroppedRowTests::rolledUpStripIgnoresThePlacement()
{
    // A rolled-up container has no body for its row to leave.
    auto request = focusedRequest();
    request.shaded = true;
    request.badgeLabelText = QStringLiteral("Container");
    request.badgeLabelWidth = 80.0;
    const auto plan = build(request);
    QCOMPARE(render(plan, Dropped), render(plan));
}

QTEST_MAIN(DroppedRowTests)
#include "tst_droppedrow.moc"

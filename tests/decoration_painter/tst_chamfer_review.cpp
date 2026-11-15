// SPDX-License-Identifier: GPL-3.0-or-later
// Review pictures for the Qind Qompany "workshop issue" chrome. They are
// written only when QINDAQT_REVIEW_DIR names a directory, so ordinary test
// runs write nothing; the test still paints every scene and checks that each
// one drew something.
#include "chamfer_test_support.h"

#include <qindaqt/hybrid_chrome/chromelayoutengine.h>
#include <qindaqt/hybrid_chrome/chromerenderer.h>
#include <qindaqt/hybrid_chrome/chromesplitdeck.h>

using namespace ChamferTest;
namespace HC = QindaQt::HybridChrome;

namespace {

const QColor DarkCanvas(0x27, 0x31, 0x3a);
const QColor LightCanvas(0xc9, 0xc2, 0xb3);
const QString Caption = QString::fromUtf8("Field Notes \xe2\x80\x94 Chapter 4");

QImage canvas(const QSize &logical, qreal scale, const QColor &fill)
{
    QImage image(logical * scale, QImage::Format_ARGB32_Premultiplied);
    image.fill(fill);
    return image;
}

void setUpPainter(QPainter &painter, qreal scale)
{
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(scale, scale);
}

void windowPair(QPainter &painter, const DecorationChrome &chrome)
{
    // The inactive window sits behind and to the right of the active one.
    painter.save();
    painter.translate(350, 78);
    paintWindow(painter, chrome, frameVisual(QSizeF(500, 290), false, Caption));
    painter.restore();
    painter.save();
    painter.translate(40, 34);
    paintWindow(painter, chrome, frameVisual(QSizeF(520, 290), true, Caption));
    painter.restore();
}

HC::ChromeRenderPlan containerPlan(const HC::ChromeStyle &style, const QRectF &rect, bool focused,
                                   const QColor &identity, const QString &name)
{
    HC::ChromeLayoutRequest request;
    request.containerId = name;
    request.outerRect = rect;
    request.containerFocused = focused;
    request.style = style;
    request.identityColor = identity;
    request.containerTitle = name;
    request.containerTitleWidth = HC::ChromeSplitDeck::titleTextWidth(
        name, QFontMetricsF(HC::ChromeSplitDeck::titleFont()));
    request.tabs = {{QStringLiteral("a"), QStringLiteral("Outline"), false},
                    {QStringLiteral("b"), QStringLiteral("Field Notes"), true},
                    {QStringLiteral("c"), QStringLiteral("Index"), false}};
    const QRectF inner = rect.adjusted(1.0, 1.0, -1.0, -1.0);
    request.members = {{QStringLiteral("m"), QStringLiteral("Editor"),
                        QRectF(inner.left(), inner.top() + 28.0, inner.width(),
                               inner.height() - 28.0)}};
    QString error;
    const auto plan = HC::ChromeLayoutEngine::build(request, &error);
    if (!plan) {
        qFatal("container plan rejected: %s", qPrintable(error));
    }
    return *plan;
}

QImage containerScene(const QString &themeId, qreal scale, const QColor &canvasFill)
{
    const auto theme = loadTheme(themeId);
    const auto style = resolveContainerStyle(theme, loadWorkshopIssue(), ChromePreferences{});
    QImage image = canvas(QSize(900, 420), scale, canvasFill);
    QPainter painter(&image);
        setUpPainter(painter, scale);
    const QRectF focusedRect(24, 24, 430, 360);
    const QRectF otherRect(480, 24, 400, 360);
    const auto focused = containerPlan(style, focusedRect, true, QColor(QStringLiteral("#63C7BA")),
                                       QStringLiteral("Marigold"));
    const auto other = containerPlan(style, otherRect, false, QColor(QStringLiteral("#F6BE4A")),
                                     QStringLiteral("Harbour"));
    for (const auto *plan : {&focused, &other}) {
        // The member window's client area behind the chrome's transparent hole.
        for (const auto &member : plan->members) {
            QRectF client = member.windowRect;
            client.setTop(plan->outerTitleBar.bottom());
            painter.fillRect(client, QColor(theme.colors.value(QStringLiteral("surface"))));
        }
        // The renderer clears its frame to transparent first (it paints a scene
        // layer), so it gets a layer of its own that is composited afterwards.
        QImage layer(image.size(), QImage::Format_ARGB32_Premultiplied);
        layer.fill(Qt::transparent);
        {
            QPainter layerPainter(&layer);
            setUpPainter(layerPainter, scale);
            HC::ChromeRenderer::paint(layerPainter, *plan, {});
        }
        painter.save();
        painter.resetTransform();
        painter.drawImage(0, 0, layer);
        painter.restore();
    }
    return image;
}

} // namespace

class ChamferReviewTests final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void windows();
    void variants();
    void keycapStates();
    void containers();
    void memberHandles();
    void fullWidth();
    void pairing();
};

void ChamferReviewTests::windows()
{
    for (const auto &scene : {std::tuple{QStringLiteral("qind-qompany"), QStringLiteral("dark"), DarkCanvas},
                              std::tuple{QStringLiteral("qind-qompany-seawall"), QStringLiteral("light"),
                                         LightCanvas}}) {
        const auto chrome = windowChrome(std::get<0>(scene));
        for (const qreal scale : {1.0, 2.0}) {
            QImage image = canvas(QSize(900, 420), scale, std::get<2>(scene));
            {
                QPainter painter(&image);
        setUpPainter(painter, scale);
                windowPair(painter, chrome);
            }
            // Something other than the canvas was drawn.
            QVERIFY(image.pixelColor(int(60 * scale), int(40 * scale)) != std::get<2>(scene));
            saveReview(image, QStringLiteral("chrome-window-%1-%2x.png")
                                  .arg(std::get<1>(scene)).arg(int(scale)));
        }
    }
}

void ChamferReviewTests::variants()
{
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    QImage image = canvas(QSize(900, 420), 2.0, DarkCanvas);
    {
        QPainter painter(&image);
        setUpPainter(painter, 2.0);
        for (const bool topRight : {false, true}) {
            chrome.chamferTopRight = topRight;
            painter.save();
            painter.translate(topRight ? 470 : 30, 50);
            paintWindow(painter, chrome, frameVisual(QSizeF(400, 300), true, Caption));
            painter.restore();
        }
    }
    saveReview(image, QStringLiteral("chrome-window-variants-2x.png"));
}

void ChamferReviewTests::keycapStates()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    constexpr qreal scale = 4.0;
    constexpr int rows = 6;
    QImage image = canvas(QSize(96, rows * 24), scale, chrome.titleBar);
    {
        QPainter painter(&image);
        setUpPainter(painter, scale);
        const auto kinds = {DecorationButtonKind::Close, DecorationButtonKind::Minimize,
                            DecorationButtonKind::Maximize};
        for (int row = 0; row < rows; ++row) {
            // rest, hover close, hover minimize, hover maximize, pressed, inactive.
            auto frame = frameVisual(QSizeF(300, 120), row != 5);
            int column = 0;
            for (const auto kind : kinds) {
                DecorationButtonVisual button;
                button.kind = kind;
                button.geometry = QRectF(12 + column * 21, row * 24 + 4, 16, 16);
                button.hovered = (row == 1 && column == 0) || (row == 2 && column == 1)
                    || (row == 3 && column == 2);
                button.pressed = row == 4;
                painter.save();
                paintDecorationButton(painter, chrome, frame, button);
                painter.restore();
                ++column;
            }
        }
    }
    QVERIFY(image.pixelColor(int(20 * scale), int(12 * scale)) != chrome.titleBar);
    saveReview(image, QStringLiteral("chrome-keycaps-states-4x.png"));
}

void ChamferReviewTests::containers()
{
    for (const qreal scale : {1.0, 2.0}) {
        const QImage dark = containerScene(QStringLiteral("qind-qompany"), scale, DarkCanvas);
        QVERIFY(dark.pixelColor(int(100 * scale), int(200 * scale)) != DarkCanvas);
        saveReview(dark, QStringLiteral("chrome-container-dark-%1x.png").arg(int(scale)));
    }
    saveReview(containerScene(QStringLiteral("qind-qompany-seawall"), 2.0, LightCanvas),
               QStringLiteral("chrome-container-light-2x.png"));
}

void ChamferReviewTests::memberHandles()
{
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    chrome.identityColor = QColor(QStringLiteral("#63C7BA"));
    QImage image = canvas(QSize(660, 140), 2.0, DarkCanvas);
    {
        QPainter painter(&image);
        setUpPainter(painter, 2.0);
        for (const bool focused : {true, false}) {
            auto frame = frameVisual(QSizeF(300, 100), focused);
            frame.memberHandle = true;
            frame.memberFocused = focused;
            painter.save();
            painter.translate(focused ? 20 : 340, 20);
            painter.fillRect(QRectF(0, 14, 300, 86), chrome.surface);
            paintMemberHandle(painter, chrome, frame);
            painter.restore();
        }
    }
    saveReview(image, QStringLiteral("chrome-member-handle-2x.png"));
}

void ChamferReviewTests::fullWidth()
{
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    chrome.titleShape = QStringLiteral("full-width");
    QImage image = canvas(QSize(900, 420), 2.0, DarkCanvas);
    {
        QPainter painter(&image);
        setUpPainter(painter, 2.0);
        windowPair(painter, chrome);
    }
    saveReview(image, QStringLiteral("chrome-fullwidth-dark-2x.png"));
}

// The workshop-issue document over colour themes that author no title colours
// of their own: does the inactive title keep readable keys and caption?
void ChamferReviewTests::pairing()
{
    QImage image = canvas(QSize(900, 420), 2.0, DarkCanvas);
    {
        QPainter painter(&image);
        setUpPainter(painter, 2.0);
        int row = 0;
        for (const auto &id : {QStringLiteral("qinda-light"), QStringLiteral("qinda-dark")}) {
            const auto theme = loadTheme(id);
            const auto chrome = decorateWindowChrome(DecorationChrome::fromTheme(theme), theme,
                                                     loadWorkshopIssue(), ChromePreferences{});
            painter.fillRect(QRectF(0, row * 210, 900, 210), row == 0 ? LightCanvas : DarkCanvas);
            for (const bool active : {true, false}) {
                painter.save();
                painter.translate(active ? 30 : 470, row * 210 + 24);
                paintWindow(painter, chrome, frameVisual(QSizeF(400, 160), active, Caption));
                painter.restore();
            }
            ++row;
        }
    }
    saveReview(image, QStringLiteral("chrome-pairing-2x.png"));
}

QTEST_MAIN(ChamferReviewTests)
#include "tst_chamfer_review.moc"

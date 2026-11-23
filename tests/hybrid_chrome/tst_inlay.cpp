// SPDX-License-Identifier: LGPL-3.0-or-later
// Urushi lacquer-inlay container chrome (ADR-0465) and unmistakable active
// split-pane / multi-tab focus clarity.
#include "qindaqt/hybrid_chrome/chromelayoutengine.h"
#include "qindaqt/hybrid_chrome/chromerenderer.h"
#include "qindaqt/hybrid_chrome/chromesplitdeck.h"

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QtTest>

using namespace QindaQt::HybridChrome;

namespace {

ChromePalette urushiDarkPalette()
{
    ChromePalette p;
    p.surface = QColor("#171318");
    p.surfaceRaised = QColor("#231D25");
    p.border = QColor("#3E3442");
    p.text = QColor("#F5EFE6");
    p.textMuted = QColor("#B9AD9E");
    p.accent = QColor("#E8B85A");
    p.titleBar = QColor("#1E1820");
    p.titleBarInactive = QColor("#141016");
    p.close = QColor("#E05A4E");
    p.minimize = QColor("#E2B14B");
    p.maximize = QColor("#4FA88B");
    return p;
}

ChromePalette urushiLightPalette()
{
    ChromePalette p;
    p.surface = QColor("#F7F3EC");
    p.surfaceRaised = QColor("#FFFDF9");
    p.border = QColor("#CBC1B3");
    p.text = QColor("#1B161B");
    p.textMuted = QColor("#5F554B");
    p.accent = QColor("#8C5808");
    p.titleBar = QColor("#ECE4D8");
    p.titleBarInactive = QColor("#E2DACF");
    p.close = QColor("#C6463B");
    p.minimize = QColor("#B88318");
    p.maximize = QColor("#2F7D63");
    return p;
}

ChromeLayoutRequest splitRequest(bool dark, int focusedMemberIndex, bool threePane = false)
{
    ChromeLayoutRequest req;
    req.containerId = QStringLiteral("urushi-split");
    req.containerTitle = QStringLiteral("Atelier Workspace");
    req.containerTitleIsGenerated = false;
    req.outerRect = QRectF(0.0, 0.0, 1000.0, 620.0);
    req.containerFocused = focusedMemberIndex >= 0;
    req.metrics.dividerVisualThickness = 4.0;
    req.style = ChromeStyle::standard(ButtonSide::Left);
    req.style.titleLayout = ContainerTitleLayout::SplitDeck;
    req.style.palette = dark ? urushiDarkPalette() : urushiLightPalette();
    req.style.material.inlayChrome = true;
    req.style.material.highlight = true;
    req.style.material.opacity = 0.96;
    req.tabs = {
        {QStringLiteral("page-1"), QStringLiteral("Code + Terminal"), true},
        {QStringLiteral("page-2"), QStringLiteral("Browser"), false},
        {QStringLiteral("page-3"), QStringLiteral("Docs"), false},
    };
    if (!threePane) {
        req.members = {
            {QStringLiteral("m-left"), QStringLiteral("Editor"),
             QRectF(1.0, 29.0, 497.0, 590.0), focusedMemberIndex == 0},
            {QStringLiteral("m-right"), QStringLiteral("Terminal"),
             QRectF(502.0, 29.0, 497.0, 590.0), focusedMemberIndex == 1},
        };
        req.dividers = {
            {QStringLiteral("div-v"), DividerOrientation::Vertical, 500.0, 29.0, 619.0},
        };
    } else {
        // 3-pane T-split: left full-height pane + top-right + bottom-right panes.
        req.members = {
            {QStringLiteral("m-left"), QStringLiteral("Editor"),
             QRectF(1.0, 29.0, 497.0, 590.0), focusedMemberIndex == 0},
            {QStringLiteral("m-tr"), QStringLiteral("Browser"),
             QRectF(502.0, 29.0, 497.0, 293.0), focusedMemberIndex == 1},
            {QStringLiteral("m-br"), QStringLiteral("Terminal"),
             QRectF(502.0, 326.0, 497.0, 293.0), focusedMemberIndex == 2},
        };
        req.dividers = {
            {QStringLiteral("div-v"), DividerOrientation::Vertical, 500.0, 29.0, 619.0},
            {QStringLiteral("div-h"), DividerOrientation::Horizontal, 324.0, 502.0, 999.0},
        };
    }
    return req;
}

QImage renderPlan(const ChromeRenderPlan &plan,
                  ChromeTitleRowPlacement placement = ChromeTitleRowPlacement::Attached)
{
    QImage img(plan.outerFrame.size().toSize(), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    ChromeRenderer::paint(p, plan, {}, placement);
    return img;
}

bool closeColor(const QColor &a, const QColor &b, int tol = 28)
{
    return std::abs(a.red() - b.red()) <= tol
        && std::abs(a.green() - b.green()) <= tol
        && std::abs(a.blue() - b.blue()) <= tol;
}

} // namespace

class InlayAndSplitFocusTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void activeSplitPaneHighlightsAdjacentDividerAndHeaderRailOnly();
    void threePaneSplitIsolatesFocusedDividerSpan();
    void memberHolesRemainCompletelyTransparent();
    void droppedFromTopKeepsInlayCleanWithoutMemberLeak();
    void reviewSplitFocusRenders();
    void reviewKineticaSplitFocus();
};

void InlayAndSplitFocusTests::activeSplitPaneHighlightsAdjacentDividerAndHeaderRailOnly()
{
    const auto planLeft = ChromeLayoutEngine::build(splitRequest(true, 0));
    const auto planRight = ChromeLayoutEngine::build(splitRequest(true, 1));
    QVERIFY(planLeft && planRight);

    const QImage leftImg = renderPlan(*planLeft);
    const QImage rightImg = renderPlan(*planRight);

    // Outer left edge belongs to left pane: full border when left focused,
    // dimmed border when right focused.
    QVERIFY(closeColor(leftImg.pixelColor(0, 300), planLeft->identity.border, 10));
    QVERIFY(leftImg.pixelColor(0, 300) != rightImg.pixelColor(0, 300));
    // Outer right edge mirrors it.
    QVERIFY(closeColor(rightImg.pixelColor(999, 300), planRight->identity.border, 10));
    QVERIFY(rightImg.pixelColor(999, 300) != leftImg.pixelColor(999, 300));

    // Shared divider highlights in identity border for the focused split.
    QVERIFY(closeColor(leftImg.pixelColor(500, 120), planLeft->identity.border, 40));

    // Header rail directly above the focused top-row pane inside titleTab/deckPiece.
    const QPoint leftRail(qRound(planLeft->titleTab.center().x()), 27);
    QVERIFY(closeColor(leftImg.pixelColor(leftRail), planLeft->identity.border, 30));
}

void InlayAndSplitFocusTests::threePaneSplitIsolatesFocusedDividerSpan()
{
    // Focus bottom-right pane (index 2): horizontal divider glows, lower half of
    // vertical divider glows, upper half of vertical divider (between unfocused
    // left & top-right panes) stays quiet palette.border!
    const auto plan = ChromeLayoutEngine::build(splitRequest(true, 2, true));
    QVERIFY(plan);
    const QImage img = renderPlan(*plan);

    // Upper vertical divider (y=120): neither left nor top-right is focused -> quiet!
    QCOMPARE(img.pixelColor(500, 120).name(), plan->style.palette.border.name());
    // Lower vertical divider (y=480): touches focused bottom-right -> vivid accent!
    QVERIFY(closeColor(img.pixelColor(500, 480), plan->identity.border, 40));
    // Horizontal divider (x=700, y=324): touches focused bottom-right -> vivid accent!
    QVERIFY(closeColor(img.pixelColor(700, 324), plan->identity.border, 40));
}

void InlayAndSplitFocusTests::memberHolesRemainCompletelyTransparent()
{
    for (const bool dark : {true, false}) {
        const auto plan = ChromeLayoutEngine::build(splitRequest(dark, 1, true));
        QVERIFY(plan);
        const QImage img = renderPlan(*plan);
        for (const auto &member : plan->members) {
            QCOMPARE(img.pixelColor(member.windowRect.center().toPoint()), QColor(Qt::transparent));
            QCOMPARE(img.pixelColor(member.windowRect.topLeft().toPoint() + QPoint(2, 2)),
                     QColor(Qt::transparent));
        }
    }
}

void InlayAndSplitFocusTests::droppedFromTopKeepsInlayCleanWithoutMemberLeak()
{
    const auto plan0 = ChromeLayoutEngine::build(splitRequest(true, 0));
    const auto plan1 = ChromeLayoutEngine::build(splitRequest(true, 1));
    QVERIFY(plan0 && plan1);
    const QImage dropped0 = renderPlan(*plan0, ChromeTitleRowPlacement::DroppedFromTop);
    const QImage dropped1 = renderPlan(*plan1, ChromeTitleRowPlacement::DroppedFromTop);
    QCOMPARE(dropped0, dropped1);
    QCOMPARE(dropped0.pixelColor(500, 200), QColor(Qt::transparent));
}

void InlayAndSplitFocusTests::reviewSplitFocusRenders()
{
    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (dir.isEmpty()) {
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    }
    QDir().mkpath(dir);

    struct Case {
        QString file;
        bool dark;
        int focused;
        bool threePane;
    };
    const QList<Case> cases{
        {QStringLiteral("split-focus-urushi-dark-3pane.png"), true, 2, true},
        {QStringLiteral("split-focus-urushi-washi-light-2pane.png"), false, 0, false},
    };
    for (const auto &c : cases) {
        const auto plan = ChromeLayoutEngine::build(splitRequest(c.dark, c.focused, c.threePane));
        QVERIFY(plan);
        const QImage chrome = renderPlan(*plan);

        // Composite over simulated desktop backdrop + realistic CSD/SSD pane content
        // so the review image shows the real visual contrast across panes.
        QImage out(1060, 680, QImage::Format_ARGB32_Premultiplied);
        out.fill(c.dark ? QColor("#0B090C") : QColor("#E4DDD2"));
        QPainter p(&out);
        p.translate(30, 30);

        for (qsizetype i = 0; i < plan->members.size(); ++i) {
            const auto &m = plan->members[i];
            const bool isFocused = m.focused;
            p.fillRect(m.windowRect, c.dark ? QColor("#141016") : QColor("#FCF9F4"));
            // Simulated member handlebar (matching Layer 1 + Layer 2 colors).
            const QRectF bar(m.windowRect.left(), m.windowRect.top(), m.windowRect.width(), 24.0);
            p.fillRect(bar, isFocused ? plan->identity.border : plan->style.palette.titleBarInactive);
            if (isFocused) {
                p.setPen(QPen(plan->identity.border, 2.5));
                p.setBrush(Qt::NoBrush);
                p.drawRect(m.windowRect.adjusted(1.25, 1.25, -1.25, -1.25));
            }
            p.setPen(isFocused ? plan->identity.indexBadgeInk : plan->style.palette.textMuted);
            p.drawText(bar, Qt::AlignCenter,
                       isFocused ? m.title + QStringLiteral("  [ACTIVE]") : m.title);
            p.setPen(plan->style.palette.textMuted);
            p.drawText(m.windowRect.adjusted(18, 42, -18, -18),
                       Qt::AlignLeft | Qt::AlignTop,
                       isFocused ? QStringLiteral("Focused split pane\n- Vivid active handlebar + 2.5px frame\n- Illuminated adjacent divider segment\n- Dimmed inactive sibling borders")
                                 : QStringLiteral("Inactive sibling pane\n- Calm neutral handlebar\n- Quiet muted divider & outer edge"));
        }
        p.drawImage(0, 0, chrome);
        p.end();
        QVERIFY(out.save(QDir(dir).filePath(c.file)));
    }
}


void InlayAndSplitFocusTests::reviewKineticaSplitFocus()
{
    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    struct Case { QString file; bool dark; int focused; bool threePane; };
    const QList<Case> cases{
        {QStringLiteral("split-focus-kinetica-night-3pane.png"), true, 2, true},
        {QStringLiteral("split-focus-kinetica-press-2pane.png"), false, 0, false},
    };
    for (const auto &c : cases) {
        auto req = splitRequest(c.dark, c.focused, c.threePane);
        req.style.material.inlayChrome = false;
        req.style.material.pressChrome = true;
        req.style.palette.surface = c.dark ? QColor("#101742") : QColor("#F7F9FD");
        req.style.palette.surfaceRaised = c.dark ? QColor("#18215C") : QColor("#FFFFFF");
        req.style.palette.border = c.dark ? QColor("#6E82FF") : QColor("#182A96");
        req.style.palette.text = c.dark ? QColor("#F7F8FC") : QColor("#0D154A");
        req.style.palette.textMuted = c.dark ? QColor("#BCC6FF") : QColor("#2E3F96");
        req.style.palette.accent = c.dark ? QColor("#FF527B") : QColor("#C9163E");
        req.style.palette.titleBar = c.dark ? QColor("#101742") : QColor("#FFFFFF");
        req.style.palette.titleBarInactive = c.dark ? QColor("#0E1438") : QColor("#E6ECF8");
        req.identityColor = c.dark ? QColor("#FF527B") : QColor("#C9163E");
        req.containerTitle = QStringLiteral("Kinetica Studio");

        const auto plan = ChromeLayoutEngine::build(req);
        QVERIFY(plan);
        const QImage chrome = renderPlan(*plan);
        QVERIFY(!chrome.isNull());

        if (dir.isEmpty()) {
            continue;
        }
        QDir().mkpath(dir);
        QImage out(1080, 700, QImage::Format_ARGB32_Premultiplied);
        out.fill(c.dark ? QColor("#090E29") : QColor("#EEF2FA"));
        QPainter p(&out);
        p.translate(30, 30);

        // Hard graphic offset shadow under the entire split container.
        p.setPen(Qt::NoPen);
        p.setBrush(c.dark ? QColor("#030516") : QColor("#15258F"));
        p.drawRect(plan->outerFrame.translated(8.0, 8.0));

        const QColor volt = c.dark ? QColor("#CEFF3A") : QColor("#E0214A");
        const QColor voltInk = c.dark ? QColor("#090E29") : QColor("#FFFFFF");
        for (qsizetype i = 0; i < plan->members.size(); ++i) {
            const auto &m = plan->members[i];
            const bool isFocused = m.focused;
            p.fillRect(m.windowRect, c.dark ? QColor("#0D1336") : QColor("#FFFFFF"));
            const QRectF bar(m.windowRect.left(), m.windowRect.top(), m.windowRect.width(), 28.0);
            p.fillRect(bar, isFocused ? volt : plan->style.palette.titleBarInactive);
            if (isFocused) {
                p.setPen(Qt::NoPen);
                p.setBrush(c.dark ? QColor("#FF527B") : QColor("#15258F"));
                p.drawRect(QRectF(bar.left(), bar.top(), 7.0, bar.height()));
                p.setPen(QPen(volt, 3.0));
                p.setBrush(Qt::NoBrush);
                p.drawRect(m.windowRect.adjusted(1.5, 1.5, -1.5, -1.5));
            }
            p.setPen(isFocused ? voltInk : plan->style.palette.textMuted);
            QFont f = p.font();
            f.setBold(isFocused);
            p.setFont(f);
            p.drawText(bar.adjusted(14, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft,
                       isFocused ? (m.title.toUpper() + QStringLiteral("   [ACTIVE]")) : m.title);
            p.setPen(plan->style.palette.textMuted);
            p.drawText(m.windowRect.adjusted(18, 44, -18, -18),
                       Qt::AlignLeft | Qt::AlignTop,
                       isFocused ? QStringLiteral("ACTIVE SPLIT PANE\n- High-voltage Acid-Volt / Signal-Coral header & 3px perimeter\n- Illuminated active divider segment touching ONLY this pane\n- Calm recessed monochrome outlines on unfocused siblings")
                                 : QStringLiteral("Inactive sibling pane\n- Quiet monochrome draft handlebar\n- Unlit divider between inactive panes"));
        }
        p.drawImage(0, 0, chrome);
        p.end();
        QVERIFY(out.save(QDir(dir).filePath(c.file)));
    }
}

QTEST_MAIN(InlayAndSplitFocusTests)
#include "tst_inlay.moc"

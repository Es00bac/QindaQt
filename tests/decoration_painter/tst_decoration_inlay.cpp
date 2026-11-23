// SPDX-License-Identifier: GPL-3.0-or-later
// Urushi "lacquer-inlay" window chrome and 17th button style "medallions"
// (ADR-0465), plus high-visibility focused member handlebar framing.
#include "chamfer_test_support.h"

#include <qindaqt/decoration_painter/decoration_button_style.h>

#include <QDir>
#include <QPainter>

using namespace ChamferTest;
using QindaQt::Themes::DecorationThemeSpec;

namespace {

QColor rgb(const QString &name) { return QColor(name); }

QImage paintWindowImage(const DecorationChrome &chrome, const QSizeF &size,
                        bool active, bool maximized)
{
    QImage image(size.toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    auto frame = frameVisual(size, active);
    frame.maximized = maximized;
    ChamferTest::paintWindow(painter, chrome, frame);
    return image;
}

DecorationThemeSpec loadLacquerInlay()
{
    const auto result = QindaQt::Themes::DecorationThemeLoader::fromFile(
        sourcePath(QStringLiteral("data/decorations/lacquer-inlay.json")));
    if (!result.ok) {
        qFatal("lacquer-inlay: %s", qPrintable(result.error));
    }
    return result.theme;
}

DecorationChrome urushiChrome(const QString &themeId)
{
    const auto theme = loadTheme(themeId);
    return decorateWindowChrome(DecorationChrome::fromTheme(theme), theme,
                                loadLacquerInlay(), ChromePreferences{});
}

QImage medallionImage(const DecorationChrome &chrome, DecorationButtonKind kind,
                      bool active, bool hovered, bool pressed)
{
    QImage image(40, 28, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    auto frame = frameVisual(QSizeF(300, 120), active);
    DecorationButtonVisual button;
    button.kind = kind;
    button.geometry = QRectF(12, 6, 16, 16);
    button.hovered = hovered;
    button.pressed = pressed;
    paintDecorationButton(painter, chrome, frame, button);
    return image;
}

} // namespace

class DecorationInlayTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void documentAndUrushiThemesLoad();
    void lacquerInlayChromeResolvesAndRoundTrips();
    void titleTabPaintsActiveInlayRailOnlyWhenFocused();
    void medallionsRenderDistinctRestHoverPressedInactive();
    void focusedMemberHandleWearsVividBorderAndGrip();
    void reviewContactSheet();
    void reviewKineticaChrome();
};

void DecorationInlayTests::documentAndUrushiThemesLoad()
{
    const auto document = loadLacquerInlay();
    QCOMPARE(document.cornerStyle, QStringLiteral("inlay"));
    QCOMPARE(document.titleDressing, QStringLiteral("inlay"));
    QVERIFY(!document.liveryColor.isValid());
    QCOMPARE(document.decoration.buttonStyle, QStringLiteral("medallions"));
    QCOMPARE(document.decoration.containerTitleLayout, QStringLiteral("split-deck"));
    for (const auto *id : {"qinda-urushi", "qinda-urushi-washi"}) {
        const auto theme = loadTheme(QString::fromLatin1(id));
        QCOMPARE(theme.schemaVersion, 2);
        QCOMPARE(theme.cornerStyle, QStringLiteral("inlay"));
        QCOMPARE(theme.decorationTheme, QStringLiteral("lacquer-inlay"));
        QCOMPARE(theme.iconTheme, QStringLiteral("QindaOrbit"));
    }
    QCOMPARE(loadTheme(QStringLiteral("qinda-urushi")).variant, QStringLiteral("dark"));
    QCOMPARE(loadTheme(QStringLiteral("qinda-urushi-washi")).variant, QStringLiteral("light"));
}

void DecorationInlayTests::lacquerInlayChromeResolvesAndRoundTrips()
{
    for (const auto *id : {"qinda-urushi", "qinda-urushi-washi"}) {
        const auto chrome = urushiChrome(QString::fromLatin1(id));
        QCOMPARE(chrome.cornerStyle, QStringLiteral("inlay"));
        QCOMPARE(chrome.titleDressing, QStringLiteral("inlay"));
        QCOMPARE(chrome.buttonStyle, QStringLiteral("medallions"));
        QVERIFY(chrome.inlayed());
        QVERIFY(chrome.inlayDressing());
        QVERIFY(!chrome.chamfered());
        QVERIFY(decorationFrameRadius(chrome, false) >= 10.0);

        const auto roundTripped = DecorationChrome::fromVariantMap(chrome.toVariantMap());
        QCOMPARE(roundTripped.cornerStyle, chrome.cornerStyle);
        QCOMPARE(roundTripped.titleDressing, chrome.titleDressing);
        QCOMPARE(roundTripped.buttonStyle, chrome.buttonStyle);
        QVERIFY(roundTripped.inlayed());
        QVERIFY(roundTripped.inlayDressing());
    }
}

void DecorationInlayTests::titleTabPaintsActiveInlayRailOnlyWhenFocused()
{
    for (const auto *id : {"qinda-urushi", "qinda-urushi-washi"}) {
        const auto chrome = urushiChrome(QString::fromLatin1(id));
        const auto active = paintWindowImage(chrome, QSizeF(520.0, 140.0), true, false);
        const auto inactive = paintWindowImage(chrome, QSizeF(520.0, 140.0), false, false);
        QVERIFY(active != inactive);
        // Active title bottom seam has a gilded inlay highlight near center of tab.
        const int y = qRound(decorationTitleHeight(chrome)) - 2;
        QVERIFY(active.pixelColor(160, y) != inactive.pixelColor(160, y));
    }
}

void DecorationInlayTests::medallionsRenderDistinctRestHoverPressedInactive()
{
    for (const auto *id : {"qinda-urushi", "qinda-urushi-washi"}) {
        const auto chrome = urushiChrome(QString::fromLatin1(id));
        for (const auto kind : {DecorationButtonKind::Close,
                                DecorationButtonKind::Minimize,
                                DecorationButtonKind::Maximize}) {
            const auto rest = medallionImage(chrome, kind, true, false, false);
            const auto hover = medallionImage(chrome, kind, true, true, false);
            const auto pressed = medallionImage(chrome, kind, true, true, true);
            const auto inactive = medallionImage(chrome, kind, false, false, false);
            QVERIFY(rest.pixelColor(20, 14).alpha() > 200);
            QVERIFY(rest != hover);
            QVERIFY(hover != pressed);
            QVERIFY(rest != inactive);
        }
    }
}

void DecorationInlayTests::focusedMemberHandleWearsVividBorderAndGrip()
{
    auto chrome = urushiChrome(QStringLiteral("qinda-urushi"));
    chrome.identityColor = rgb("#E8B85A");
    const QSizeF size(340.0, 180.0);

    const auto paintHandle = [&](bool focused) {
        QImage image(size.toSize(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        DecorationFrameVisual frame;
        frame.size = size;
        frame.active = focused;
        frame.memberHandle = true;
        frame.memberFocused = focused;
        paintMemberHandle(painter, chrome, frame);
        for (const auto &button : layoutMemberHandleButtons(chrome, size)) {
            paintDecorationButton(painter, chrome, frame, button);
        }
        return image;
    };

    const QImage focused = paintHandle(true);
    const QImage unfocused = paintHandle(false);
    // Focused member's left/bottom frame border wears the gold focus accent,
    // while unfocused sibling keeps calm neutral border.
    QCOMPARE(focused.pixelColor(1, 90).name(), chrome.identityColor.name());
    QVERIFY(unfocused.pixelColor(1, 90).name() != chrome.identityColor.name());
    QCOMPARE(focused.pixelColor(170, 178).name(), chrome.identityColor.name());
    QVERIFY(unfocused.pixelColor(170, 178).name() != chrome.identityColor.name());
    // Handlebar row y=7 wears identityColor when focused, quiet inactive when not.
    QCOMPARE(focused.pixelColor(80, 7).name(), chrome.identityColor.name());
    QVERIFY(unfocused.pixelColor(80, 7).name() != chrome.identityColor.name());
}

void DecorationInlayTests::reviewContactSheet()
{
    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (dir.isEmpty()) {
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    }
    QDir().mkpath(dir);

    for (const auto *id : {"qinda-urushi", "qinda-urushi-washi"}) {
        const QString themeId = QString::fromLatin1(id);
        const auto chrome = urushiChrome(themeId);
        const bool isDark = themeId == QLatin1String("qinda-urushi");

        QImage sheet(1140, 560, QImage::Format_ARGB32_Premultiplied);
        sheet.fill(isDark ? QColor("#0B090C") : QColor("#E4DDD2"));
        QPainter p(&sheet);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Top row: Active vs Inactive Urushi windows with Medallion buttons.
        const auto activeWin = paintWindowImage(chrome, QSizeF(520.0, 210.0), true, false);
        const auto inactiveWin = paintWindowImage(chrome, QSizeF(520.0, 210.0), false, false);
        p.drawImage(30, 30, activeWin);
        p.drawImage(590, 30, inactiveWin);

        // Bottom row: Focused vs Unfocused Member Handles (split panes) + enlarged medallions.
        auto splitChrome = chrome;
        splitChrome.identityColor = isDark ? QColor("#E8B85A") : QColor("#8C5808");
        for (int i = 0; i < 2; ++i) {
            const bool focused = (i == 0);
            QImage pane(520, 220, QImage::Format_ARGB32_Premultiplied);
            pane.fill(Qt::transparent);
            QPainter pp(&pane);
            pp.fillRect(QRectF(2, DecorationMemberHandleHeight, 516, 220 - DecorationMemberHandleHeight - 2),
                        isDark ? QColor("#151117") : QColor("#FBF8F3"));
            DecorationFrameVisual frame;
            frame.size = QSizeF(520, 220);
            frame.active = focused;
            frame.memberHandle = true;
            frame.memberFocused = focused;
            paintMemberHandle(pp, splitChrome, frame);
            for (const auto &button : layoutMemberHandleButtons(splitChrome, frame.size)) {
                paintDecorationButton(pp, splitChrome, frame, button);
            }
            pp.setPen(isDark ? QColor("#F5EFE6") : QColor("#1B161B"));
            pp.drawText(QRectF(24, 56, 472, 130), Qt::AlignLeft | Qt::AlignTop,
                        focused ? QStringLiteral("ACTIVE SPLIT PANE\nVivid accent handlebar + 2.5px all-around focus border\n+ illuminated grip & flanking pips")
                                : QStringLiteral("INACTIVE SIBLING PANE\nQuiet neutral handlebar + 1px neutral hairline border\n+ dimmed grip"));
            p.drawImage(30 + i * 560, 280, pane);
        }

        // Bottom strip: medallion button state matrix (rest / hover / pressed / inactive).
        const QList<QPair<QString, std::tuple<bool, bool, bool>>> states{
            {QStringLiteral("Rest"), {true, false, false}},
            {QStringLiteral("Hover"), {true, true, false}},
            {QStringLiteral("Pressed"), {true, true, true}},
            {QStringLiteral("Inactive"), {false, false, false}},
        };
        int sx = 30;
        for (const auto &[label, st] : states) {
            auto [act, hov, prs] = st;
            p.setPen(isDark ? QColor("#B9AD9E") : QColor("#5F554B"));
            p.drawText(QRectF(sx, 514, 100, 24), Qt::AlignVCenter | Qt::AlignLeft, label);
            int bx = sx + 68;
            for (const auto kind : {DecorationButtonKind::Close,
                                    DecorationButtonKind::Minimize,
                                    DecorationButtonKind::Maximize}) {
                const auto img = medallionImage(chrome, kind, act, hov, prs);
                p.drawImage(bx, 512, img);
                bx += 32;
            }
            sx += 265;
        }
        p.end();
        QVERIFY(sheet.save(QDir(dir).filePath(
            QStringLiteral("decoration-inlay-%1.png").arg(themeId))));
    }
}


void DecorationInlayTests::reviewKineticaChrome()
{
    const auto stamps = decorationButtonStyle(QStringLiteral("stamps"));
    QCOMPARE(stamps.name, QStringLiteral("stamps"));
    QCOMPARE(stamps.fill, DecorationButtonFill::Stamp);

    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    for (const bool isDark : {true, false}) {
        const QString themeId = isDark ? QStringLiteral("qinda-kinetica-night")
                                       : QStringLiteral("qinda-kinetica-press");
        DecorationChrome chrome;
        chrome.surface = isDark ? QColor("#101742") : QColor("#F7F9FD");
        chrome.surfaceRaised = isDark ? QColor("#18215C") : QColor("#FFFFFF");
        chrome.titleBar = isDark ? QColor("#18215C") : QColor("#FFFFFF");
        chrome.titleBarInactive = isDark ? QColor("#0E1438") : QColor("#E6ECF8");
        chrome.border = isDark ? QColor("#6E82FF") : QColor("#182A96");
        chrome.text = isDark ? QColor("#F7F8FC") : QColor("#0D154A");
        chrome.textMuted = isDark ? QColor("#BCC6FF") : QColor("#2E3F96");
        chrome.livery = isDark ? QColor("#FF527B") : QColor("#C9163E");
        chrome.close = isDark ? QColor("#FF4D6D") : QColor("#E0214A");
        chrome.minimize = isDark ? QColor("#38F2FF") : QColor("#1B3BF5");
        chrome.maximize = isDark ? QColor("#CEFF3A") : QColor("#AEE800");
        chrome.restore = isDark ? QColor("#7B8CFF") : QColor("#00AED6");
        chrome.buttonSide = QStringLiteral("left");
        chrome.buttonStyle = QStringLiteral("stamps");
        chrome.cornerStyle = QStringLiteral("press");
        chrome.titleDressing = QStringLiteral("press");
        chrome.cornerRadius = 4.0;

        QImage sheet(1160, 580, QImage::Format_ARGB32_Premultiplied);
        sheet.fill(isDark ? QColor("#090E29") : QColor("#EEF2FA"));
        QPainter p(&sheet);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal titleH = decorationTitleHeight(chrome);
        const QSizeF cell = decorationButtonCell(chrome);
        const qreal gap = decorationButtonGap(chrome);

        for (int i = 0; i < 2; ++i) {
            const bool active = (i == 0);
            const int ox = 30 + i * 560;
            const int oy = 24;
            if (active) {
                p.setPen(Qt::NoPen);
                p.setBrush(isDark ? QColor("#030516") : QColor("#15258F"));
                p.drawRoundedRect(QRectF(ox + 7, oy + 7, 520, 224), 4, 4);
            }
            QImage win(520, 224, QImage::Format_ARGB32_Premultiplied);
            win.fill(Qt::transparent);
            QPainter wp(&win);
            wp.fillRect(QRectF(0, 0, 520, 224), chrome.surface);
            DecorationFrameVisual frame;
            frame.size = QSizeF(520, 224);
            frame.active = active;
            paintDecorationTitle(wp, chrome, frame);
            qreal bx = 14.0;
            const qreal by = (titleH - cell.height()) * 0.5;
            for (const auto kind : {DecorationButtonKind::Close,
                                    DecorationButtonKind::Minimize,
                                    DecorationButtonKind::Maximize}) {
                DecorationStyledButton sb;
                sb.kind = kind;
                sb.geometry = QRectF(bx, by, cell.width(), cell.height());
                sb.active = active;
                sb.glyphVisible = true;
                paintStyledButton(wp, stamps, chrome, sb);
                bx += cell.width() + gap;
            }
            wp.setPen(active ? chrome.text : chrome.textMuted);
            QFont tf = wp.font();
            tf.setBold(active);
            wp.setFont(tf);
            wp.drawText(QRectF(bx + 12.0, 0, 340, titleH),
                        Qt::AlignVCenter | Qt::AlignLeft,
                        active ? QStringLiteral("KINETICA // ACTIVE CHROMA PRESS")
                               : QStringLiteral("Kinetica // Inactive Draft Window"));
            wp.drawText(QRectF(24, 62, 472, 130), Qt::AlignLeft | Qt::AlignTop,
                        active ? QStringLiteral("ACTIVE WINDOW\n- Bold 2px ink border + solid +7px hard offset shadow\n- Tri-color printshop registration stripe\n- Procedural Risograph halftone header wash\n- Tactile Bauhaus stamp buttons (with offset press shadows)")
                               : QStringLiteral("INACTIVE WINDOW\n- Quiet flat monochrome outline\n- Wireframe draft window stamps\n- Zero visual competition with active window"));
            p.drawImage(ox, oy, win);
        }

        for (int i = 0; i < 2; ++i) {
            const bool focused = (i == 0);
            DecorationChrome splitChrome = chrome;
            splitChrome.identityColor = chrome.livery;
            QImage pane(520, 210, QImage::Format_ARGB32_Premultiplied);
            pane.fill(isDark ? QColor("#0C1233") : QColor("#FFFFFF"));
            QPainter pp(&pane);
            DecorationFrameVisual frame;
            frame.size = QSizeF(520, 210);
            frame.active = focused;
            frame.memberHandle = true;
            frame.memberFocused = focused;
            paintMemberHandle(pp, splitChrome, frame);
            const auto mhLayout = layoutMemberHandle(splitChrome, frame.size);
            for (const auto &slot : mhLayout.buttons) {
                DecorationStyledButton sb;
                sb.kind = slot.kind;
                sb.geometry = slot.geometry;
                sb.active = focused;
                sb.glyphVisible = true;
                paintStyledButton(pp, stamps, splitChrome, sb);
            }
            pp.setPen(chrome.text);
            pp.drawText(QRectF(24, 52, 472, 130), Qt::AlignLeft | Qt::AlignTop,
                        focused ? QStringLiteral("ACTIVE SPLIT PANE HANDLE\n- Vivid Acid-Volt registration cap + halftone micro-dots\n- 2.5px all-around focus frame + illuminated grip & pips")
                                : QStringLiteral("INACTIVE SIBLING PANE HANDLE\n- Recessed flat monochrome handlebar + dimmed grip"));
            p.drawImage(30 + i * 560, 274, pane);
        }

        const QList<QPair<QString, std::tuple<bool, bool, bool>>> states{
            {QStringLiteral("Rest"), {true, false, false}},
            {QStringLiteral("Hover"), {true, true, false}},
            {QStringLiteral("Pressed"), {true, true, true}},
            {QStringLiteral("Inactive"), {false, false, false}},
        };
        int sx = 30;
        for (const auto &[label, st] : states) {
            auto [act, hov, prs] = st;
            p.setPen(chrome.text);
            p.drawText(QRectF(sx, 514, 100, 24), Qt::AlignVCenter | Qt::AlignLeft, label);
            int bx = sx + 74;
            for (const auto kind : {DecorationButtonKind::Close,
                                    DecorationButtonKind::Minimize,
                                    DecorationButtonKind::Maximize}) {
                QImage btnImg(28, 28, QImage::Format_ARGB32_Premultiplied);
                btnImg.fill(Qt::transparent);
                QPainter bp(&btnImg);
                DecorationStyledButton sb;
                sb.kind = kind;
                sb.geometry = QRectF(3, 3, 22, 22);
                sb.active = act;
                sb.hovered = hov;
                sb.pressed = prs;
                sb.glyphVisible = true;
                paintStyledButton(bp, stamps, chrome, sb);
                p.drawImage(bx, 510, btnImg);
                bx += 36;
            }
            sx += 265;
        }
        p.end();
        QVERIFY(!sheet.isNull());
        if (!dir.isEmpty()) {
            QDir().mkpath(dir);
            QVERIFY(sheet.save(QDir(dir).filePath(
                QStringLiteral("decoration-press-%1.png").arg(themeId))));
        }
    }
}

QTEST_MAIN(DecorationInlayTests)
#include "tst_decoration_inlay.moc"

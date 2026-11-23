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

QTEST_MAIN(DecorationInlayTests)
#include "tst_decoration_inlay.moc"

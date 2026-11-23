// SPDX-License-Identifier: GPL-3.0-or-later
// Qind Qompany "workshop issue" window chrome: the data loads, the chamfer
// tab and livery paint where the contract says, keycaps look like keys, the
// shadow follows the cut, and every new key is additive and default-off.
#include "chamfer_test_support.h"

#include <qindaqt/decoration_painter/decoration_button_style.h>
#include <qindaqt/decoration_painter/decoration_shadow.h>

using namespace ChamferTest;
using QindaQt::Themes::DecorationThemeSpec;

namespace {

constexpr qreal TabFrameWidth = 520.0;

QColor rgb(const QString &name) { return QColor(name); }

void verifyColor(const QColor &actual, const QColor &expected, int tolerance = 2)
{
    QVERIFY2(std::abs(actual.red() - expected.red()) <= tolerance
                 && std::abs(actual.green() - expected.green()) <= tolerance
                 && std::abs(actual.blue() - expected.blue()) <= tolerance
                 && actual.alpha() == 255,
             qPrintable(actual.name(QColor::HexArgb) + " != " + expected.name()));
}

// One key painted alone on a transparent 40 x 24 image.
QImage keyImage(const DecorationChrome &chrome, DecorationButtonKind kind, bool active,
                bool hovered, bool pressed)
{
    QImage image(40, 24, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    auto frame = frameVisual(QSizeF(300, 120), active);
    DecorationButtonVisual button;
    button.kind = kind;
    button.geometry = QRectF(10, 4, 16, 16);
    button.hovered = hovered;
    button.pressed = pressed;
    paintDecorationButton(painter, chrome, frame, button);
    return image;
}

} // namespace

class DecorationChamferTests final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void documentAndBothThemesLoad();
    void workshopChromeResolvesAsAuthored();
    void inactiveTitleDefersToTheColourThemeWhenTheDocumentOmitsIt();
    void activeInsetLineStartsRightOfTheStripe();
    void newKeysAreAdditiveAndRoundTrip();
    void v1ThemesRejectCornerStyle();
    void tabCornerIsCutAndFilledFlat();
    void liveryStripeMarksOnlyTheActiveWindow();
    void insetLineFollowsTheCutAndSkipsTheBottom();
    void tabWidthButtonsAndCutoutAgreeForEveryStyle();
    void roundChromeIsUntouched();
    void shadowFollowsTheCutNotARoundedApproximation();
    void fullWidthBarCutsItsCornerAndKeepsASquareBody();
    void maximizedTabHasNoCut();
    void keycapsRestHoverPressedInactive();
    void keycapsOnALightTheme();
    void memberHandleCutsItsCorner();
    void chromeBorderRadiusIsZeroForChamfer();
};

void DecorationChamferTests::documentAndBothThemesLoad()
{
    const auto document = loadWorkshopIssue();
    QCOMPARE(document.cornerStyle, QStringLiteral("chamfer"));
    QCOMPARE(document.titleDressing, QStringLiteral("livery"));
    QCOMPARE(document.liveryColor, rgb("#F6BE4A"));
    QCOMPARE(document.decoration.buttonStyle, QStringLiteral("keycaps"));
    QCOMPARE(document.decoration.containerTitleLayout, QStringLiteral("split-deck"));
    for (const auto *id : {"qind-qompany", "qind-qompany-seawall"}) {
        const auto theme = loadTheme(QString::fromLatin1(id));
        QCOMPARE(theme.schemaVersion, 2);
        QCOMPARE(theme.cornerStyle, QStringLiteral("chamfer"));
        QCOMPARE(theme.decorationTheme, QStringLiteral("workshop-issue"));
        QCOMPARE(theme.iconTheme, QStringLiteral("QindaCopperplate"));
    }
    QCOMPARE(loadTheme(QStringLiteral("qind-qompany")).variant, QStringLiteral("dark"));
    QCOMPARE(loadTheme(QStringLiteral("qind-qompany-seawall")).variant, QStringLiteral("light"));
}

void DecorationChamferTests::workshopChromeResolvesAsAuthored()
{
    for (const auto *id : {"qind-qompany", "qind-qompany-seawall"}) {
        const auto chrome = windowChrome(QString::fromLatin1(id));
        QCOMPARE(chrome.cornerStyle, QStringLiteral("chamfer"));
        QCOMPARE(chrome.titleDressing, QStringLiteral("livery"));
        QCOMPARE(chrome.buttonStyle, QStringLiteral("keycaps"));
        QCOMPARE(chrome.buttonSide, QStringLiteral("left"));
        QCOMPARE(chrome.livery, rgb("#F6BE4A"));
        // The enamel title is clean: the authored bar must not switch on wear.
        QVERIFY(!chrome.titleWorn);
        QVERIFY(chrome.chamfered());
        QVERIFY(chrome.liveryDressing());
        QCOMPARE(chrome.titleBar, rgb("#1E3341"));
        QCOMPARE(chrome.titleBarInactive,
                 rgb(QString::fromLatin1(id) == QLatin1String("qind-qompany") ? "#13212B" : "#4A5C66"));
        QCOMPARE(decorationFrameRadius(chrome, false), 0.0);
        QCOMPARE(decorationChamferCut(chrome, false), 9.0);
        QCOMPARE(decorationChamferCut(chrome, true), 0.0);
    }
}

void DecorationChamferTests::inactiveTitleDefersToTheColourThemeWhenTheDocumentOmitsIt()
{
    // workshop-issue authors titleBarColor only; the inactive colour comes from
    // each colour theme's own inline decoration block.
    QVERIFY(!loadWorkshopIssue().decoration.titleBarInactiveColor.isValid());
    const auto dark = windowChrome(QStringLiteral("qind-qompany"));
    QCOMPARE(dark.titleBar, rgb("#1E3341"));
    QCOMPARE(dark.titleBarInactive, rgb("#13212B"));
    const auto light = windowChrome(QStringLiteral("qind-qompany-seawall"));
    QCOMPARE(light.titleBar, rgb("#1E3341"));
    QCOMPARE(light.titleBarInactive, rgb("#4A5C66"));
    // A document colour that is present still wins.
    auto document = loadWorkshopIssue();
    document.decoration.titleBarInactiveColor = rgb("#223344");
    const auto theme = loadTheme(QStringLiteral("qind-qompany-seawall"));
    const auto overridden = decorateWindowChrome(DecorationChrome::fromTheme(theme), theme, document,
                                                 ChromePreferences{});
    QCOMPARE(overridden.titleBarInactive, rgb("#223344"));
    // A theme that authors no inactive colour: the active colour stands for both.
    auto bare = loadTheme(QStringLiteral("qinda-light"));
    bare.decoration.titleBarInactiveColor = QColor();
    const auto fallback = decorateWindowChrome(DecorationChrome::fromTheme(bare), bare,
                                               loadWorkshopIssue(), ChromePreferences{});
    QCOMPARE(fallback.titleBarInactive, rgb("#1E3341"));
}

void DecorationChamferTests::activeInsetLineStartsRightOfTheStripe()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const QImage active = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), true));
    const QColor tab = rgb("#1E3341");
    // Column 3 is stripe only (no inset line through it); the line is column 7.
    verifyColor(active.pixelColor(3, 16), rgb("#F6BE4A"), 2);
    QVERIFY(active.pixelColor(7, 12).lightness() > tab.lightness());
    QVERIFY(active.pixelColor(5, 12).lightness() == tab.lightness());
    // The top run still follows the cut and reaches the stripe-side corner.
    QVERIFY(active.pixelColor(40, 3).lightness() > tab.lightness());
    // Inactive titles keep the line at column 3.
    const QImage inactive = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), false));
    QVERIFY(inactive.pixelColor(3, 16).lightness() > rgb("#13212B").lightness());
}

void DecorationChamferTests::newKeysAreAdditiveAndRoundTrip()
{
    // Defaults publish none of the new keys.
    const auto plain = DecorationChrome::fromTheme(loadTheme(QStringLiteral("qind-qompany"))).toVariantMap();
    for (const auto *key : {"cornerStyle", "titleDressing", "livery"}) {
        QVERIFY2(!plain.contains(QString::fromLatin1(key)), key);
    }
    DecorationChrome chrome = windowChrome(QStringLiteral("qind-qompany"));
    const auto map = chrome.toVariantMap();
    QCOMPARE(map.value(QStringLiteral("cornerStyle")).toString(), QStringLiteral("chamfer"));
    QCOMPARE(map.value(QStringLiteral("titleDressing")).toString(), QStringLiteral("livery"));
    QCOMPARE(map.value(QStringLiteral("livery")).value<QColor>(), rgb("#F6BE4A"));
    QCOMPARE(map.value(QStringLiteral("titleWorn")).toBool(), false);
    const auto decoded = DecorationChrome::fromVariantMap(map);
    QCOMPARE(decoded.cornerStyle, chrome.cornerStyle);
    QCOMPARE(decoded.titleDressing, chrome.titleDressing);
    QCOMPARE(decoded.livery, chrome.livery);
    QCOMPARE(decoded.toVariantMap(), map);
    // Tolerant decode: junk keeps the defaults.
    const auto junk = DecorationChrome::fromVariantMap(
        {{QStringLiteral("cornerStyle"), QStringLiteral("bevel")},
         {QStringLiteral("titleDressing"), 7},
         {QStringLiteral("livery"), QStringLiteral("not a colour")}});
    QVERIFY(junk.cornerStyle.isEmpty() && junk.titleDressing.isEmpty() && !junk.livery.isValid());
    // The internal top-right switch is never published.
    chrome.chamferTopRight = true;
    QCOMPARE(chrome.toVariantMap(), map);

    // The document and theme maps: chamfer keys appear only off their defaults.
    const auto document = loadWorkshopIssue();
    const auto documentMap = document.toVariantMap();
    QCOMPARE(documentMap.value(QStringLiteral("cornerStyle")).toString(), QStringLiteral("chamfer"));
    QCOMPARE(documentMap.value(QStringLiteral("titleDressing")).toString(), QStringLiteral("livery"));
    QCOMPARE(documentMap.value(QStringLiteral("liveryColor")).value<QColor>(), rgb("#F6BE4A"));
    DecorationThemeSpec neutral;
    neutral.id = QStringLiteral("neutral");
    for (const auto *key : {"cornerStyle", "titleDressing", "liveryColor"}) {
        QVERIFY2(!neutral.toVariantMap().contains(QString::fromLatin1(key)), key);
    }
    auto roundTheme = loadTheme(QStringLiteral("qind-qompany"));
    QVERIFY(roundTheme.toVariantMap().contains(QStringLiteral("cornerStyle")));
    roundTheme.cornerStyle = QStringLiteral("round");
    QVERIFY(!roundTheme.toVariantMap().contains(QStringLiteral("cornerStyle")));
    QVERIFY(!loadTheme(QStringLiteral("qinda-graphite")).toVariantMap().contains(QStringLiteral("cornerStyle")));
}

void DecorationChamferTests::v1ThemesRejectCornerStyle()
{
    const QByteArray v1 = R"({"schemaVersion":1,"id":"x","name":"X","variant":"dark",
        "cornerStyle":"chamfer","colors":{"surface":"#112233"}})";
    const auto rejected = QindaQt::Themes::ThemeLoader::fromJson(v1, QStringLiteral("v1"));
    QVERIFY(!rejected.ok);
    QVERIFY2(rejected.error.contains(QStringLiteral("cornerStyle")), qPrintable(rejected.error));
    const QByteArray bad = R"({"schemaVersion":2,"id":"x","name":"X","variant":"dark",
        "cornerStyle":"bevel","colors":{"surface":"#112233"}})";
    QVERIFY(!QindaQt::Themes::ThemeLoader::fromJson(bad, QStringLiteral("bad")).ok);
}

void DecorationChamferTests::tabCornerIsCutAndFilledFlat()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const auto frame = frameVisual(QSizeF(TabFrameWidth, 200), true);
    const QImage image = paintTitleOnly(chrome, frame);
    // The cut: nothing at the bounding corner or just inside the diagonal.
    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(image.pixelColor(2, 2).alpha(), 0);
    QCOMPARE(image.pixelColor(3, 3).alpha(), 0);
    // Beyond the cut the tab is the flat title colour.
    verifyColor(image.pixelColor(14, 1), rgb("#1E3341"));
    verifyColor(image.pixelColor(12, 12), rgb("#1E3341"));
    // The top-right corner is square: the last column of the tab is painted.
    const qreal tabWidth = decorationTitleTabWidth(chrome, frame);
    QVERIFY(tabWidth < TabFrameWidth);
    QVERIFY(image.pixelColor(int(tabWidth) - 1, 0).alpha() > 200);
    // The strip beside the tab stays clear.
    QCOMPARE(image.pixelColor(int(tabWidth) + 30, 5).alpha(), 0);
    // No catch light, no gradient: a column of tab pixels away from lines.
    for (int y = 6; y < 22; ++y) {
        verifyColor(image.pixelColor(10, y), rgb("#1E3341"));
    }
}

void DecorationChamferTests::liveryStripeMarksOnlyTheActiveWindow()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const QImage active = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), true));
    for (const int x : {0, 1, 2}) {
        verifyColor(active.pixelColor(x, 16), rgb("#F6BE4A"), 6);
    }
    // 4 px wide: the fifth column is the tab again.
    verifyColor(active.pixelColor(4, 16), rgb("#1E3341"), 6);
    // The stripe follows the cut: bounding-corner pixels stay transparent.
    QCOMPARE(active.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(active.pixelColor(1, 2).alpha(), 0);
    // It runs the full tab height.
    verifyColor(active.pixelColor(2, 22), rgb("#F6BE4A"), 6);
    const QImage inactive = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), false));
    verifyColor(inactive.pixelColor(2, 16), rgb("#13212B"), 4);
    verifyColor(inactive.pixelColor(12, 12), rgb("#13212B"));
    // Clean enamel with no stripe colour anywhere on the inactive tab.
    for (int x = 1; x < 12; ++x) {
        QVERIFY(inactive.pixelColor(x, 16).red() < 80);
    }
}

void DecorationChamferTests::insetLineFollowsTheCutAndSkipsTheBottom()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const auto frame = frameVisual(QSizeF(TabFrameWidth, 200), false);
    const QImage image = paintTitleOnly(chrome, frame);
    const QColor tab = rgb("#13212B");
    const auto lighter = [&](int x, int y) {
        return image.pixelColor(x, y).lightness() > tab.lightness();
    };
    // Inactive tab (stripe-free): the line is a faint column 3 px in on the
    // left, a faint row 3 px down on top.
    QVERIFY(lighter(3, 16));
    QVERIFY(lighter(40, 3));
    QVERIFY(!lighter(40, 6));
    QVERIFY(!lighter(40, 2));
    // It follows the diagonal: a pixel on the offset diagonal is lighter than
    // the tab beside it; the same diagonal one cut-width further in is not.
    // (7, 6) is centred on x + y = 9 + 3.5 * sqrt(2), the offset diagonal.
    QVERIFY(lighter(7, 6));
    QVERIFY(!lighter(5, 5));
    // Open at the bottom: just above the seam, between the two verticals, the
    // tab is flat (no horizontal inset line near the bottom).
    for (int x = 20; x < 60; ++x) {
        QVERIFY2(!lighter(x, 20), qPrintable(QString::number(x)));
    }
    // 8 percent when inactive, 14 when active: the faint line is fainter.
    const QImage active = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), true));
    const int rise = active.pixelColor(40, 3).lightness() - rgb("#1E3341").lightness();
    const int riseInactive = image.pixelColor(40, 3).lightness() - tab.lightness();
    QVERIFY2(rise > riseInactive, qPrintable(QStringLiteral("%1 vs %2").arg(rise).arg(riseInactive)));
}

void DecorationChamferTests::tabWidthButtonsAndCutoutAgreeForEveryStyle()
{
    for (const auto &theme : {QStringLiteral("qind-qompany"), QStringLiteral("qind-qompany-seawall")}) {
        for (const auto &style : decorationButtonStyles()) {
            auto chrome = windowChrome(theme);
            chrome.buttonStyle = style.name;
            chrome.buttonSide = QStringLiteral("left");
            chrome.titleShape = QStringLiteral("tab");
            const auto frame = frameVisual(QSizeF(TabFrameWidth, 190), true, QStringLiteral("Console"));
            const qreal width = decorationTitleTabWidth(chrome, frame);
            const QString label = theme + QLatin1Char('/') + style.name;
            QVERIFY2(width >= 120 && width < frame.size.width(), qPrintable(label));
            const auto cutout = decorationTransparentTitleRegion(chrome, frame);
            QVERIFY2(cutout.contains(QPoint(500, 5)) && !cutout.contains(QPoint(10, 5)),
                     qPrintable(label));
            for (const auto &control : layoutDecorationButtons(chrome, frame.size)) {
                QVERIFY2(control.geometry.right() < width, qPrintable(label));
                // Keys start after the livery stripe.
                QVERIFY2(control.geometry.left() >= DecorationLiveryStripeWidth, qPrintable(label));
            }
            const QImage tab = paintTitleOnly(chrome, frame, true);
            QCOMPARE(tab.pixelColor(500, 5).alpha(), 0);
            QVERIFY2(tab.pixelColor(int(width) - 2, 12).alpha() > 0, qPrintable(label));
            // Fill, cutout and geometry share one tab: the width survives the map.
            const auto decoded = DecorationChrome::fromVariantMap(chrome.toVariantMap());
            QCOMPARE(decorationTitleTabWidth(decoded, frame), width);
        }
    }
    // Keycaps keep a clear gap to the stripe: 4 px stripe, then the cluster.
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const auto buttons = layoutDecorationButtons(chrome, QSizeF(TabFrameWidth, 190));
    QCOMPARE(buttons.size(), 3);
    QCOMPARE(buttons.first().geometry.left(), 16.0);
}

void DecorationChamferTests::roundChromeIsUntouched()
{
    // A round chrome with the keycaps style paints no chamfer and no stripe.
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    chrome.cornerStyle.clear();
    chrome.titleDressing.clear();
    chrome.livery = QColor();
    chrome.cornerRadius = 10;
    QVERIFY(!chrome.chamfered());
    const auto style = decorationVisualStyleFor(chrome, false);
    QCOMPARE(style.chamferCut, 0.0);
    QCOMPARE(style.cornerRadius, 10.0);
    QCOMPARE(decorationFrameRadius(chrome, false), 10.0);
    const auto buttons = layoutDecorationButtons(chrome, QSizeF(TabFrameWidth, 190));
    QCOMPARE(buttons.first().geometry.left(), 12.0);
    const QImage image = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), true));
    // Round corner: the pixel on the 45 degree line at 9 px is inside the arc.
    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    // (3, 3) is inside a 10 px arc but inside a 9 px cut's outside.
    QVERIFY(image.pixelColor(3, 3).alpha() > 0);
}

void DecorationChamferTests::shadowFollowsTheCutNotARoundedApproximation()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const auto frame = frameVisual(QSizeF(TabFrameWidth, 200), true);
    const auto style = decorationVisualStyleFor(chrome, false);
    QCOMPARE(style.chamferCut, 9.0);
    const auto shadow = decorationShadowTexture(style, chrome, frame);
    QVERIFY(!shadow.image.isNull());
    const int extent = int(shadow.padding.left());
    const auto alphaAt = [&](qreal x, qreal y) {
        return shadow.image.pixelColor(int(std::floor(x)) + extent, int(std::floor(y)) + extent).alpha();
    };
    // Inside the silhouette (tab, body, and the join) there is no shadow.
    QCOMPARE(alphaAt(40, 10), 0);
    QCOMPARE(alphaAt(10, 25), 0);
    QCOMPARE(alphaAt(300, 26), 0);
    // Beside the tab, above the body: shadow (it is outside the silhouette).
    const qreal tabWidth = decorationTitleTabWidth(chrome, frame);
    QVERIFY(alphaAt(tabWidth + 5, 20) > 0);
    // In the cut, the shadow is a function of the distance to the diagonal:
    // a pixel 1.4 px outside the diagonal is darker than the bounding corner.
    const int onDiagonal = alphaAt(3.0, 3.0);
    QVERIFY(onDiagonal > 0);
    // Rounded-corner shadow would reach the exact bounding corner as if it
    // were 9 px from the silhouette; the true distance there is 9/sqrt(2).
    const int corner = alphaAt(0.0, 0.0);
    QVERIFY2(corner > alphaAt(-6.0, -6.0), "falloff continues away from the cut");
    QVERIFY2(onDiagonal >= corner, "the cut edge is the strongest part of the cut shadow");
    // The distance from the corner pixel to the cut edge is 9/sqrt2 - 0.5: its
    // alpha must match the smoothstep of exactly that distance.
    const qreal distance = 4.5 * std::sqrt(2.0) - 0.7071;
    const qreal progress = 1.0 - distance / style.shadowExtent;
    const qreal falloff = progress * progress * (3.0 - 2.0 * progress);
    const int expected = qRound(255.0 * style.shadowOpacity * falloff);
    QVERIFY2(std::abs(corner - expected) <= 3,
             qPrintable(QStringLiteral("corner %1 expected %2").arg(corner).arg(expected)));
    // The generic (no tab) chamfer texture exists and is square-bottomed.
    const auto generic = decorationShadowTexture(style);
    QVERIFY(!generic.image.isNull());
}

void DecorationChamferTests::fullWidthBarCutsItsCornerAndKeepsASquareBody()
{
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    chrome.titleShape = QStringLiteral("full-width");
    const auto frame = frameVisual(QSizeF(TabFrameWidth, 200), true);
    QCOMPARE(decorationTitleTabWidth(chrome, frame), TabFrameWidth);
    QImage image(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        paintDecorationTitle(painter, chrome, frame);
    }
    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(image.pixelColor(2, 2).alpha(), 0);
    verifyColor(image.pixelColor(14, 1), rgb("#1E3341"));
    // Square body: the frame outline reaches the bottom corners.
    QVERIFY(image.pixelColor(0, 199).alpha() > 150);
    QVERIFY(image.pixelColor(TabFrameWidth - 1, 199).alpha() > 150);
    // The top-right corner of a full-width bar is square by default ...
    QVERIFY(image.pixelColor(TabFrameWidth - 1, 0).alpha() > 200);
    // ... and cut when the internal switch asks for both corners.
    chrome.chamferTopRight = true;
    QImage both(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied);
    both.fill(Qt::transparent);
    {
        QPainter painter(&both);
        paintDecorationTitle(painter, chrome, frame);
    }
    QCOMPARE(both.pixelColor(TabFrameWidth - 1, 0).alpha(), 0);
    QCOMPARE(both.pixelColor(0, 0).alpha(), 0);
}

void DecorationChamferTests::maximizedTabHasNoCut()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    auto frame = frameVisual(QSizeF(TabFrameWidth, 200), true);
    frame.maximized = true;
    const QImage image = paintTitleOnly(chrome, frame);
    // The screen corner is square, so the tab fills it; the stripe still paints.
    QVERIFY(image.pixelColor(0, 0).alpha() > 200);
    verifyColor(image.pixelColor(1, 12), rgb("#F6BE4A"), 6);
    QCOMPARE(decorationBorders(chrome, true), QMarginsF(0.0, 24.0, 0.0, 0.0));
}

void DecorationChamferTests::keycapsRestHoverPressedInactive()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    const QString keycaps = QStringLiteral("keycaps");
    const auto &style = decorationButtonStyle(keycaps);
    QCOMPARE(style.name, QStringLiteral("keycaps"));
    QCOMPARE(style.fill, DecorationButtonFill::Keycap);
    QCOMPARE(style.size, 16.0);
    QCOMPARE(style.spacing, 5.0);
    QCOMPARE(style.stroke, 1.5);
    QVERIFY(style.titleTab);
    QCOMPARE(style.glyphs, DecorationGlyphFamily::Lines);
    QVERIFY(std::any_of(decorationButtonStyles().cbegin(), decorationButtonStyles().cend(),
                        [](const auto &s) { return s.name == QLatin1String("keycaps"); }));

    // Plate is the cell inset by 1 px: x 11..24, y 5..18; face rows 5..16.
    const QImage rest = keyImage(chrome, DecorationButtonKind::Close, true, false, false);
    verifyColor(rest.pixelColor(13, 7), rgb("#F3EBDD"));
    verifyColor(rest.pixelColor(17, 16), rgb("#F3EBDD"));
    verifyColor(rest.pixelColor(17, 17), rgb("#B9AE9B"));
    verifyColor(rest.pixelColor(17, 18), rgb("#B9AE9B"));
    QCOMPARE(rest.pixelColor(17, 21).alpha(), 0);
    // Navy legend on the face (the close cross passes through the centre).
    const QColor centre = rest.pixelColor(17, 11);
    QVERIFY2(centre.red() < 120 && centre.blue() < 140, qPrintable(centre.name()));

    // Hover: the face is that button's action colour, the skirt darker.
    struct Case { DecorationButtonKind kind; QColor colour; };
    for (const auto &entry : {Case{DecorationButtonKind::Close, chrome.close},
                              Case{DecorationButtonKind::Minimize, chrome.minimize},
                              Case{DecorationButtonKind::Maximize, chrome.maximize}}) {
        const QImage hover = keyImage(chrome, entry.kind, true, true, false);
        verifyColor(hover.pixelColor(13, 7), entry.colour);
        const QColor skirt = hover.pixelColor(17, 17);
        QVERIFY2(skirt.lightness() < entry.colour.lightness(), qPrintable(skirt.name()));
        QVERIFY(skirt.name() != rgb("#B9AE9B").name());
    }

    // Pressed: the face drops 1 px and the skirt is 1 px tall.
    const QImage pressed = keyImage(chrome, DecorationButtonKind::Close, true, false, true);
    // (A press implies the pointer is over the key: the face is its action colour.)
    QCOMPARE(pressed.pixelColor(17, 5).alpha(), 0);
    verifyColor(pressed.pixelColor(13, 8), chrome.close);
    verifyColor(pressed.pixelColor(17, 17), chrome.close);
    const QColor pressedSkirt = pressed.pixelColor(17, 18);
    QVERIFY2(pressedSkirt.lightness() < chrome.close.lightness(), qPrintable(pressedSkirt.name()));
    QCOMPARE(pressed.pixelColor(17, 19).alpha(), 0);
    // Rest has a face pixel at row 16 and skirt at row 17; pressed has the
    // face down to row 17 and one skirt row at 18.
    verifyColor(rest.pixelColor(17, 17), rgb("#B9AE9B"));

    // Inactive: about 55 percent opacity, still clearly a key.
    const QImage inactive = keyImage(chrome, DecorationButtonKind::Close, false, false, false);
    const int alpha = inactive.pixelColor(13, 7).alpha();
    QVERIFY2(alpha >= 130 && alpha <= 150, qPrintable(QString::number(alpha)));
    QVERIFY(inactive.pixelColor(17, 17).alpha() >= 130 && inactive.pixelColor(17, 17).alpha() <= 150);
}

void DecorationChamferTests::keycapsOnALightTheme()
{
    const auto chrome = windowChrome(QStringLiteral("qind-qompany-seawall"));
    const QImage rest = keyImage(chrome, DecorationButtonKind::Minimize, true, false, false);
    verifyColor(rest.pixelColor(13, 7), rgb("#F3EBDD"));
    verifyColor(rest.pixelColor(17, 17), rgb("#B9AE9B"));
    // Light theme tab fill and stripe come from the same authored colours.
    const QImage tab = paintTitleOnly(chrome, frameVisual(QSizeF(TabFrameWidth, 200), true));
    verifyColor(tab.pixelColor(2, 16), rgb("#F6BE4A"), 6);
    QCOMPARE(tab.pixelColor(0, 0).alpha(), 0);
}

void DecorationChamferTests::memberHandleCutsItsCorner()
{
    auto chrome = windowChrome(QStringLiteral("qind-qompany"));
    auto frame = frameVisual(QSizeF(300, 120), true);
    frame.memberHandle = true;
    QImage image(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        paintMemberHandle(painter, chrome, frame);
    }
    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(image.pixelColor(1, 1).alpha(), 0);
    QVERIFY(image.pixelColor(8, 3).alpha() > 200);
    // Member frame radius is zero: the bottom corners are square.
    QVERIFY(image.pixelColor(0, 119).alpha() > 150);
    // Round chrome keeps the 6 px radius.
    chrome.cornerStyle.clear();
    QImage round(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied);
    round.fill(Qt::transparent);
    {
        QPainter painter(&round);
        paintMemberHandle(painter, chrome, frame);
    }
    QVERIFY(round.pixelColor(0, 0).alpha() == 0);
    QVERIFY(round.pixelColor(2, 4).alpha() > 0);
}

void DecorationChamferTests::chromeBorderRadiusIsZeroForChamfer()
{
    // The KDecoration plugin passes decorationFrameRadius to setBorderRadius;
    // KWin cannot clip the client to a cut corner, so it must be square.
    for (const auto *id : {"qind-qompany", "qind-qompany-seawall"}) {
        const auto chrome = windowChrome(QString::fromLatin1(id));
        QCOMPARE(decorationFrameRadius(chrome, false), 0.0);
        QCOMPARE(decorationVisualStyleFor(chrome, false).cornerRadius, 0.0);
    }
}

QTEST_MAIN(DecorationChamferTests)
#include "tst_decoration_chamfer.moc"

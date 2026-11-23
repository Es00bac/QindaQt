// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/themes/decoration_theme_spec.h"
#include "qindaqt/themes/theme_catalog.h"
#include "qindaqt/themes/theme_loader.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace QindaQt::Themes;

class ThemeTests final : public QObject {
    Q_OBJECT

private slots:
    void loadsEveryBuiltInTheme();
    void everyShippedProfileNamesAnInstalledTheme();
    void requiresSemanticColorTokens();
    void qindaMacosDefinesDecorationFlow();
    void qindaBlissDefinesTheClassicBlueChrome();
    void experienceThemesAuthorTheirTitleBehaviour();
    void titleBehaviourDefaultsAndRejectsUnknownValues();
    void everyBuiltInThemeAuthorsAWindowDecoration();
    void rejectsInvalidDecorationValues();
    void acceptsNamedButtonStylesAndRejectsUnknownOnes();
    void catalogSwitchesTheme();
    void loadsSchemaV2SurfacesRadiiMotionAndAccent();
    void schemaV1DocumentsLoadWithSchemaV2Defaults();
    void schemaV1DocumentsRejectSchemaV2Keys();
    void rejectsInvalidSchemaV2Values();
    void everyBuiltInThemeRoundTripsItsOwnDocument();
    void cornerBarVariantsKeepTabBehaviorWithDistinctColorsAndRadii();
    void darkCornerBarThemesPairTheLightOnesWithReadableTabs();
    void containerTitleLayoutIsOptionalAndStrict();
    void containerDoubleClickAndVariantsAreOptionalAndStrict();
    void everyBuiltInThemeNamesItsIconFamily();
};

void ThemeTests::loadsEveryBuiltInTheme()
{
    const auto results = ThemeLoader::fromDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    QCOMPARE(results.size(), 31);
    int schemaV2 = 0;
    for (const auto &result : results) {
        QVERIFY2(result.ok, qPrintable(result.error));
        QVERIFY(result.theme.colors.value(QStringLiteral("text")).isValid());
        schemaV2 += result.theme.schemaVersion == 2 ? 1 : 0;
    }
    // ADR-0206: six theming-v2 themes, six schema-v1 originals, four
    // experience themes, two Corner Bar color/radius variants, and the three
    // dark Corner Bar treatments (ADR-0281), plus two paired Neon families,
    // plus the Qind Qompany pair.
    QCOMPARE(schemaV2, 25);
}

void ThemeTests::everyShippedProfileNamesAnInstalledTheme()
{
    QSet<QString> installed;
    const auto themes = ThemeLoader::fromDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    for (const auto &theme : themes) {
        QVERIFY2(theme.ok, qPrintable(theme.error));
        installed.insert(theme.theme.id);
    }
    const QDir profiles(QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"));
    for (const auto &file : profiles.entryList({QStringLiteral("*.json")}, QDir::Files)) {
        QFile source(profiles.filePath(file));
        QVERIFY(source.open(QIODevice::ReadOnly));
        const auto document = QJsonDocument::fromJson(source.readAll()).object();
        const auto theme = document.value(QStringLiteral("defaultTheme")).toString(QStringLiteral("qinda-dark"));
        QVERIFY2(installed.contains(theme), qPrintable(file + QStringLiteral(" references missing theme ") + theme));
    }
}

void ThemeTests::cornerBarVariantsKeepTabBehaviorWithDistinctColorsAndRadii()
{
    QSet<QString> titleColors;
    for (const auto &[id, radius] : {
             std::pair{"qinda-marigold", 2},
             std::pair{"qinda-corner-teal", 8},
             std::pair{"qinda-corner-violet", 12},
             std::pair{"qinda-marigold-dark", 2},
             std::pair{"qinda-corner-teal-dark", 8},
             std::pair{"qinda-corner-violet-dark", 12}}) {
        const auto result = ThemeLoader::fromFile(
            QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/%1.json")
                .arg(QString::fromLatin1(id)));
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.theme.decoration.buttonStyle, QStringLiteral("tab"));
        QCOMPARE(result.theme.decoration.buttonPlacement, QStringLiteral("left"));
        QCOMPARE(result.theme.decoration.titleDoubleClick, QStringLiteral("roll-up"));
        QCOMPARE(result.theme.surfaceRadius(QString(SurfaceNames::Decoration)), radius);
        // ADR-0281: every Corner Bar treatment uses the split-deck row, and
        // its container name tab rolls up on double-click like a window tab.
        QCOMPARE(result.theme.decoration.containerTitleLayout, QStringLiteral("split-deck"));
        QCOMPARE(result.theme.decoration.containerTitleDoubleClick, QStringLiteral("roll-up"));
        // ADR-0284: each names its light and dark twin.
        const QString base = QString::fromLatin1(id).remove(QStringLiteral("-dark"));
        QCOMPARE(result.theme.lightVariant, base);
        QCOMPARE(result.theme.darkVariant, base + QStringLiteral("-dark"));
        titleColors.insert(result.theme.decoration.titleBarColor.name());
    }
    QCOMPARE(titleColors.size(), 6);
}

namespace {
qreal luminance(const QColor &color)
{
    const auto channel = [](qreal value) {
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF())
        + 0.0722 * channel(color.blueF());
}

qreal contrast(const QColor &first, const QColor &second)
{
    const qreal a = luminance(first);
    const qreal b = luminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}
} // namespace

void ThemeTests::darkCornerBarThemesPairTheLightOnesWithReadableTabs()
{
    // ADR-0281: each light Corner Bar treatment has a dark twin with the same
    // behaviour, a charcoal surface, and its signature tab color kept
    // recognisable. The title tab carries text: some ink (black or white, the
    // painter's fallback) must reach 4.5:1 on both tab states.
    for (const auto &[light, dark] : {
             std::pair{"qinda-marigold", "qinda-marigold-dark"},
             std::pair{"qinda-corner-teal", "qinda-corner-teal-dark"},
             std::pair{"qinda-corner-violet", "qinda-corner-violet-dark"}}) {
        const auto load = [](const char *id) {
            return ThemeLoader::fromFile(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/%1.json")
                                             .arg(QString::fromLatin1(id)));
        };
        const auto lightTheme = load(light);
        const auto darkTheme = load(dark);
        QVERIFY2(lightTheme.ok && darkTheme.ok, qPrintable(lightTheme.error + darkTheme.error));
        const auto &theme = darkTheme.theme;
        QCOMPARE(theme.variant, QStringLiteral("dark"));
        QCOMPARE(lightTheme.theme.variant, QStringLiteral("light"));
        QVERIFY(!theme.iconTheme.isEmpty());
        QCOMPARE(theme.decoration.buttonStyle, lightTheme.theme.decoration.buttonStyle);
        QCOMPARE(theme.decoration.buttonPlacement, lightTheme.theme.decoration.buttonPlacement);
        QCOMPARE(theme.decoration.titleDoubleClick, lightTheme.theme.decoration.titleDoubleClick);
        const QColor surface = theme.colors.value(QStringLiteral("surface"));
        QVERIFY2(luminance(surface) < 0.05, qPrintable(surface.name()));
        QVERIFY(contrast(theme.colors.value(QStringLiteral("text")), surface) >= 7.0);
        // The signature hue survives the dark tuning.
        QVERIFY2(std::abs(theme.decoration.titleBarColor.hslHueF()
                          - lightTheme.theme.decoration.titleBarColor.hslHueF()) < 0.08,
                 dark);
        for (const QColor &tab : {theme.decoration.titleBarColor,
                                  theme.decoration.titleBarInactiveColor}) {
            QVERIFY2(std::max({contrast(theme.colors.value(QStringLiteral("text")), tab),
                               contrast(Qt::black, tab), contrast(Qt::white, tab)})
                         >= 4.5,
                     qPrintable(QStringLiteral("%1 tab %2").arg(QString::fromLatin1(dark),
                                                                tab.name())));
        }
        // The unfocused tab reads as dimmed against the focused one.
        QVERIFY(luminance(theme.decoration.titleBarInactiveColor)
                < luminance(theme.decoration.titleBarColor));
    }
}

void ThemeTests::containerTitleLayoutIsOptionalAndStrict()
{
    // Unauthored stays empty (classic) and adds no key to the round trip.
    const auto plain = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-glass-light.json"));
    QVERIFY2(plain.ok, qPrintable(plain.error));
    QVERIFY(plain.theme.decoration.containerTitleLayout.isEmpty());
    QVERIFY(!plain.theme.decoration.toVariantMap().contains(QStringLiteral("containerTitleLayout")));

    QFile file(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-marigold.json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    auto root = QJsonDocument::fromJson(file.readAll()).object();
    auto decoration = root.value(QStringLiteral("decoration")).toObject();
    for (const auto &[token, accepted] : {std::pair{"classic", true},
                                          std::pair{"split-deck", true},
                                          std::pair{"deck", false},
                                          std::pair{"Split-Deck", false}}) {
        decoration.insert(QStringLiteral("containerTitleLayout"), QString::fromLatin1(token));
        root.insert(QStringLiteral("decoration"), decoration);
        const auto result = ThemeLoader::fromJson(QJsonDocument(root).toJson(),
                                                  QStringLiteral("layout-probe"));
        QCOMPARE(result.ok, accepted);
        if (accepted) {
            QCOMPARE(result.theme.decoration.toVariantMap()
                         .value(QStringLiteral("containerTitleLayout")).toString(),
                     QString::fromLatin1(token));
        }
    }
}

void ThemeTests::qindaBlissDefinesTheClassicBlueChrome()
{
    // ADR-0268: the XP-like experience's theme keeps its id and blue title
    // colors, paints the bar clean, and uses the W19 blue tiles.
    const auto result = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-bliss.json"));
    QVERIFY2(result.ok, qPrintable(result.error));
    QCOMPARE(result.theme.name, QStringLiteral("Qinda Classic Blue"));
    QCOMPARE(result.theme.decoration.buttonPlacement, QStringLiteral("right"));
    QCOMPARE(result.theme.decoration.buttonStyle, QStringLiteral("blue-tiles"));
    QVERIFY(!result.theme.decoration.titleWear);
    QVERIFY(result.theme.decoration.titleBarColor.isValid());
    QVERIFY(result.theme.decoration.titleBarInactiveColor.isValid());
    QVERIFY(result.theme.decoration.restoreColor.isValid());
    // ADR-0129: a declared decoration object is authored.
    QVERIFY(result.theme.decoration.authored);
    QCOMPARE(result.theme.decoration.closeColor,
             QColor(QStringLiteral("#2d6be4")));
    QCOMPARE(result.theme.decoration.minimizeColor,
             QColor(QStringLiteral("#e23b3b")));
    QCOMPARE(result.theme.decoration.maximizeColor,
             QColor(QStringLiteral("#3da53d")));
    QCOMPARE(result.theme.decoration.restoreColor,
             QColor(QStringLiteral("#e87bd0")));

}

void ThemeTests::everyBuiltInThemeAuthorsAWindowDecoration()
{
    const auto results = ThemeLoader::fromDirectory(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    QSet<QString> visualFamilies;
    for (const auto &result : results) {
        QVERIFY2(result.ok, qPrintable(result.error));
        QVERIFY2(result.theme.decoration.authored,
                 qPrintable(result.theme.id + QStringLiteral(" has no decoration")));
        visualFamilies.insert(result.theme.decoration.buttonPlacement
                              + QLatin1Char('/')
                              + result.theme.decoration.buttonStyle
                              + QLatin1Char('/')
                              + result.theme.decoration.tabDirection);
    }
    QVERIFY2(visualFamilies.size() >= 4,
             "the bundled themes must provide several genuinely distinct window decorations");
}

void ThemeTests::qindaMacosDefinesDecorationFlow()
{
    const auto result = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-macos.json"));
    QVERIFY2(result.ok, qPrintable(result.error));
    QCOMPARE(result.theme.name, QStringLiteral("Qinda Mist"));
    QCOMPARE(result.theme.decoration.buttonPlacement, QStringLiteral("left"));
    QCOMPARE(result.theme.decoration.tabDirection, QStringLiteral("right-to-left"));
    QCOMPARE(result.theme.decoration.buttonStyle, QStringLiteral("traffic-lights"));
    QVERIFY(result.theme.decoration.hoverGlyphs);
}

void ThemeTests::rejectsInvalidDecorationValues()
{
    constexpr auto invalid = R"json({
        "schemaVersion": 1,
        "id": "bad-decoration",
        "name": "Bad Decoration",
        "variant": "dark",
        "colors": {
            "canvas": "#101010", "surface": "#202020", "surfaceRaised": "#303030",
            "border": "#404040", "text": "#ffffff", "textMuted": "#aaaaaa",
            "accent": "#80c0b0", "accentText": "#102020", "danger": "#ff6060"
        },
        "decoration": {"buttonPlacement": "middle"}
    })json";
    const auto result = ThemeLoader::fromJson(invalid, QStringLiteral("fixture"));
    QVERIFY(!result.ok);
    QVERIFY(result.error.contains(QStringLiteral("decoration")));
}

void ThemeTests::acceptsNamedButtonStylesAndRejectsUnknownOnes()
{
    // ADR-0264: a color theme's decoration block may name any style in the
    // shared list; an unknown name still fails the whole theme.
    const auto theme = [](const QString &style) {
        return QByteArray(R"json({
            "schemaVersion": 1, "id": "styled", "name": "Styled", "variant": "dark",
            "colors": {
                "canvas": "#101010", "surface": "#202020", "surfaceRaised": "#303030",
                "border": "#404040", "text": "#ffffff", "textMuted": "#aaaaaa",
                "accent": "#80c0b0", "accentText": "#102020", "danger": "#ff6060"
            },
            "decoration": {"buttonStyle": ")json")
            + style.toUtf8() + "\"}}";
    };
    for (const QString &style : DecorationThemeTokens::buttonStyles()) {
        const auto result = ThemeLoader::fromJson(theme(style), QStringLiteral("fixture"));
        QVERIFY2(result.ok, qPrintable(style + QStringLiteral(": ") + result.error));
        QCOMPARE(result.theme.decoration.buttonStyle, style);
    }
    const auto unknown = ThemeLoader::fromJson(theme(QStringLiteral("sparkles")),
                                               QStringLiteral("fixture"));
    QVERIFY(!unknown.ok);
    QVERIFY(unknown.error.contains(QStringLiteral("decoration")));
}

// ADR-0268: each experience theme carries its W19 button style and the
// title-bar behaviour its desktop expects; no theme name is a vendor's.
void ThemeTests::experienceThemesAuthorTheirTitleBehaviour()
{
    const struct {
        const char *id;
        const char *style;
        const char *doubleClick;
        const char *minimize;
        bool wear;
    } experiences[] = {
        {"qinda-bliss", "blue-tiles", "", "minimize", false},
        {"qinda-daylight", "wide", "", "minimize", true},
        {"qinda-marigold", "tab", "roll-up", "minimize", false},
        {"qinda-classic-grey", "bevel", "", "roll-up", false},
        {"qinda-graphite", "bold", "", "minimize", false},
    };
    for (const auto &experience : experiences) {
        const QString id = QString::fromLatin1(experience.id);
        const auto result = ThemeLoader::fromFile(
            QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/") + id + QStringLiteral(".json"));
        QVERIFY2(result.ok, qPrintable(result.error));
        const auto &decoration = result.theme.decoration;
        QCOMPARE(decoration.buttonStyle, QString::fromLatin1(experience.style));
        QCOMPARE(decoration.titleDoubleClick, QString::fromLatin1(experience.doubleClick));
        QCOMPARE(decoration.minimizeAction, QString::fromLatin1(experience.minimize));
        QCOMPARE(decoration.titleWear, experience.wear);
        // The keys round-trip only where the document authors them.
        const auto map = decoration.toVariantMap();
        QCOMPARE(map.contains(QStringLiteral("titleDoubleClick")),
                 !decoration.titleDoubleClick.isEmpty());
        QCOMPARE(map.contains(QStringLiteral("minimizeAction")),
                 decoration.minimizeAction != QLatin1String("minimize"));
        QCOMPARE(map.contains(QStringLiteral("titleWear")), !decoration.titleWear);
    }

    const auto results = ThemeLoader::fromDirectory(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    for (const auto &result : results) {
        QVERIFY2(result.ok, qPrintable(result.error));
        for (const char *mark : {"Windows", "Microsoft", "Luna", "Bliss", "macOS", "Apple",
                                 "BeOS", "NeXT"}) {
            QVERIFY2(!result.theme.name.contains(QString::fromLatin1(mark)),
                     qPrintable(result.theme.id + QStringLiteral(" names ")
                                + QString::fromLatin1(mark)));
        }
    }
}

void ThemeTests::titleBehaviourDefaultsAndRejectsUnknownValues()
{
    const auto theme = [](const QByteArray &decoration) {
        return QByteArray(R"json({
            "schemaVersion": 1, "id": "behaving", "name": "Behaving", "variant": "dark",
            "colors": {
                "canvas": "#101010", "surface": "#202020", "surfaceRaised": "#303030",
                "border": "#404040", "text": "#ffffff", "textMuted": "#aaaaaa",
                "accent": "#80c0b0", "accentText": "#102020", "danger": "#ff6060"
            },
            "decoration": )json")
            + decoration + "}";
    };
    // Absent keys: KWin's own double-click, a real minimize, the weathered
    // bar ADR-0124 paints for an authored title color.
    const auto plain = ThemeLoader::fromJson(theme(R"({"buttonStyle": "glyph"})"),
                                             QStringLiteral("fixture"));
    QVERIFY2(plain.ok, qPrintable(plain.error));
    QVERIFY(plain.theme.decoration.titleDoubleClick.isEmpty());
    QCOMPARE(plain.theme.decoration.minimizeAction, QStringLiteral("minimize"));
    QVERIFY(plain.theme.decoration.titleWear);
    const auto map = plain.theme.decoration.toVariantMap();
    QVERIFY(!map.contains(QStringLiteral("titleDoubleClick")));
    QVERIFY(!map.contains(QStringLiteral("minimizeAction")));
    QVERIFY(!map.contains(QStringLiteral("titleWear")));

    for (const char *action : {"maximize", "roll-up", "minimize"}) {
        const auto chosen = ThemeLoader::fromJson(
            theme(QByteArray(R"({"titleDoubleClick": ")") + action + "\"}"),
            QStringLiteral("fixture"));
        QVERIFY2(chosen.ok, qPrintable(chosen.error));
        QCOMPARE(chosen.theme.decoration.titleDoubleClick, QString::fromLatin1(action));
    }
    for (const char *invalid : {R"({"titleDoubleClick": "shade"})",
                                R"({"minimizeAction": "hide"})"}) {
        const auto rejected = ThemeLoader::fromJson(theme(invalid), QStringLiteral("fixture"));
        QVERIFY2(!rejected.ok, invalid);
        QVERIFY(rejected.error.contains(QStringLiteral("decoration")));
    }
}

void ThemeTests::requiresSemanticColorTokens()
{
    constexpr auto invalid = R"json({
        "schemaVersion": 1,
        "id": "empty",
        "name": "Empty",
        "variant": "dark",
        "colors": {"canvas": "#000000"}
    })json";
    const auto result = ThemeLoader::fromJson(invalid, QStringLiteral("fixture"));
    QVERIFY(!result.ok);
    QVERIFY(result.error.contains(QStringLiteral("color token")));
}

void ThemeTests::catalogSwitchesTheme()
{
    ThemeCatalog catalog;
    QString error;
    QVERIFY2(catalog.loadDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"), &error),
             qPrintable(error));
    QVERIFY(catalog.selectById(QStringLiteral("qinda-dusk")));
    QCOMPARE(catalog.current().value(QStringLiteral("id")).toString(), QStringLiteral("qinda-dusk"));
}

void ThemeTests::loadsSchemaV2SurfacesRadiiMotionAndAccent()
{
    const auto result = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-glass-light.json"));
    QVERIFY2(result.ok, qPrintable(result.error));
    const auto &theme = result.theme;
    QCOMPARE(theme.schemaVersion, 2);
    QCOMPARE(theme.decorationTheme, QStringLiteral("glass"));
    QCOMPARE(theme.accentMode, QStringLiteral("fixed"));
    const auto panel = theme.surface(QString(SurfaceNames::Panel));
    QVERIFY(panel.authored);
    QCOMPARE(panel.opacity, 0.78);
    QVERIFY(panel.blur);
    QVERIFY(panel.highlight);
    QCOMPARE(panel.tint, QColor(QStringLiteral("#F1F4F8")));
    QCOMPARE(panel.border, 0.6);
    // desktopIcons is authored fully transparent: icons sit on the wallpaper.
    QCOMPARE(theme.surface(QString(SurfaceNames::DesktopIcons)).opacity, 0.0);
    QCOMPARE(theme.surfaceRadius(QString(SurfaceNames::Panel)), 16);
    QCOMPARE(theme.surfaceRadius(QString(SurfaceNames::DesktopIcons)), theme.cornerRadius);
    const auto rollup = theme.motion(QString(MotionNames::Rollup));
    QVERIFY(rollup.authored);
    QCOMPARE(rollup.duration, 200);
    QCOMPARE(rollup.easing, QStringLiteral("emphasized"));
    // The round trip carries only authored v2 entries.
    const auto map = theme.toVariantMap();
    QVERIFY(map.contains(QStringLiteral("surfaces")));
    QVERIFY(map.contains(QStringLiteral("motion")));
    QCOMPARE(map.value(QStringLiteral("decorationTheme")).toString(), QStringLiteral("glass"));
    QCOMPARE(map.value(QStringLiteral("accent")).toMap().value(QStringLiteral("mode")).toString(),
             QStringLiteral("fixed"));
}

void ThemeTests::schemaV1DocumentsLoadWithSchemaV2Defaults()
{
    const auto result = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-dusk.json"));
    QVERIFY2(result.ok, qPrintable(result.error));
    const auto &theme = result.theme;
    QCOMPARE(theme.schemaVersion, 1);
    QVERIFY(theme.surfaces.isEmpty());
    QVERIFY(theme.decorationTheme.isEmpty());
    // Unauthored surfaces reproduce v1: opaque, borders on, blur following
    // blurEnabled for panels, popups and menus only (ADR-0120).
    const auto panel = theme.surface(QString(SurfaceNames::Panel));
    QVERIFY(!panel.authored);
    QCOMPARE(panel.opacity, 1.0);
    QCOMPARE(panel.blur, theme.blurEnabled);
    QVERIFY(!theme.surface(QString(SurfaceNames::Decoration)).blur);
    QCOMPARE(theme.surfaceRadius(QString(SurfaceNames::Menu)), theme.cornerRadius);
    QCOMPARE(theme.motion(QString(MotionNames::Popup)).duration, theme.motionDuration);
    QCOMPARE(theme.motion(QString(MotionNames::Popup)).easing, QStringLiteral("standard"));
    // The v1 map never grows v2 keys.
    const auto map = theme.toVariantMap();
    QVERIFY(!map.contains(QStringLiteral("surfaces")));
    QVERIFY(!map.contains(QStringLiteral("accent")));
    QVERIFY(!map.contains(QStringLiteral("decorationTheme")));
}

void ThemeTests::schemaV1DocumentsRejectSchemaV2Keys()
{
    constexpr auto document = R"json({
        "schemaVersion": 1,
        "id": "v1-with-surfaces",
        "name": "V1",
        "variant": "dark",
        "colors": {
            "canvas": "#101010", "surface": "#202020", "surfaceRaised": "#303030",
            "border": "#404040", "text": "#ffffff", "textMuted": "#aaaaaa",
            "accent": "#80c0b0", "accentText": "#102020", "danger": "#ff6060"
        },
        "surfaces": {"panel": {"opacity": 0.5}}
    })json";
    const auto result = ThemeLoader::fromJson(document, QStringLiteral("fixture"));
    QVERIFY(!result.ok);
    QVERIFY(result.error.contains(QStringLiteral("schema version 1")));
}

void ThemeTests::rejectsInvalidSchemaV2Values()
{
    const auto build = [](const char *extra) {
        return QByteArray(R"json({
            "schemaVersion": 2,
            "id": "v2-fixture",
            "name": "V2",
            "variant": "dark",
            "colors": {
                "canvas": "#101010", "surface": "#202020", "surfaceRaised": "#303030",
                "border": "#404040", "text": "#ffffff", "textMuted": "#aaaaaa",
                "accent": "#80c0b0", "accentText": "#102020", "danger": "#ff6060"
            },)json") + extra + "}";
    };
    const auto rejects = [&build](const char *extra, const char *reason) {
        const auto result = ThemeLoader::fromJson(build(extra), QStringLiteral("fixture"));
        QVERIFY2(!result.ok, extra);
        QVERIFY2(result.error.contains(QString::fromLatin1(reason)), qPrintable(result.error));
    };
    rejects(R"("surfaces": {"sidebar": {"opacity": 0.5}})", "unknown or malformed surface");
    rejects(R"("surfaces": {"panel": {"opacity": 1.5}})", "opacity");
    rejects(R"("surfaces": {"panel": {"tint": "not-a-color"}})", "tint");
    rejects(R"("radii": {"panel": 40})", "radii.panel");
    rejects(R"("motion": {"popup": {"easing": "bouncy"}})", "easing");
    rejects(R"("motion": {"popup": {"duration": 5000}})", "duration");
    rejects(R"("motion": {"flip": {"duration": 100}})", "unknown or malformed motion");
    rejects(R"("accent": {"mode": "rainbow"})", "accent.mode");
    rejects(R"("decorationTheme": "../escape")", "decorationTheme");
    // A minimal v2 document with no optional section is valid.
    const auto minimal = ThemeLoader::fromJson(build(R"("cornerRadius": 8)"),
                                               QStringLiteral("fixture"));
    QVERIFY2(minimal.ok, qPrintable(minimal.error));
    QCOMPARE(minimal.theme.surface(QString(SurfaceNames::Panel)).opacity, 1.0);
}

void ThemeTests::everyBuiltInThemeRoundTripsItsOwnDocument()
{
    // Strict round trip: every key the document authors comes back from
    // toVariantMap with the same value, so the v2 sections cannot decay into
    // silently dropped fields.
    const QDir directory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    for (const auto &file : directory.entryList({QStringLiteral("*.json")}, QDir::Files)) {
        QFile source(directory.filePath(file));
        QVERIFY(source.open(QIODevice::ReadOnly));
        const auto document = QJsonDocument::fromJson(source.readAll()).object();
        const auto loaded = ThemeLoader::fromFile(directory.filePath(file));
        QVERIFY2(loaded.ok, qPrintable(loaded.error));
        const auto map = loaded.theme.toVariantMap();
        for (auto it = document.constBegin(); it != document.constEnd(); ++it) {
            QVERIFY2(map.contains(it.key()), qPrintable(file + QLatin1String(": ") + it.key()));
            if (it.key() == QLatin1String("surfaces") || it.key() == QLatin1String("motion")
                || it.key() == QLatin1String("radii")) {
                const auto authored = it.value().toObject();
                const auto loadedSection = map.value(it.key()).toMap();
                QCOMPARE(loadedSection.keys().size(), authored.keys().size());
                for (auto entry = authored.constBegin(); entry != authored.constEnd(); ++entry) {
                    QVERIFY2(loadedSection.contains(entry.key()),
                             qPrintable(file + QLatin1String(": ") + it.key() + QLatin1Char('.')
                                        + entry.key()));
                }
            }
        }
    }
}

void ThemeTests::containerDoubleClickAndVariantsAreOptionalAndStrict()
{
    // Only the Corner Bar treatments author either key (ADR-0281, ADR-0284).
    for (const auto &result :
         ThemeLoader::fromDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"))) {
        QVERIFY2(result.ok, qPrintable(result.error));
        const bool corner = result.theme.decoration.containerTitleLayout
            == QLatin1String("split-deck");
        QCOMPARE(!result.theme.decoration.containerTitleDoubleClick.isEmpty(), corner);
        QCOMPARE(!result.theme.darkVariant.isEmpty(), corner);
    }
    QFile file(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-marigold.json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto original = QJsonDocument::fromJson(file.readAll()).object();
    const auto probe = [](const QJsonObject &root) {
        return ThemeLoader::fromJson(QJsonDocument(root).toJson(), QStringLiteral("probe"));
    };
    auto root = original;
    auto decoration = root.value(QStringLiteral("decoration")).toObject();
    decoration.insert(QStringLiteral("containerTitleDoubleClick"), QStringLiteral("spin"));
    root.insert(QStringLiteral("decoration"), decoration);
    QVERIFY(!probe(root).ok);
    for (const auto &[value, accepted] :
         {std::pair{QJsonValue(QJsonObject{{QStringLiteral("dark"), QStringLiteral("x-dark")}}), true},
          std::pair{QJsonValue(QJsonObject{{QStringLiteral("dusk"), QStringLiteral("x")}}), false},
          std::pair{QJsonValue(QJsonObject{{QStringLiteral("dark"), QStringLiteral("../x")}}), false},
          std::pair{QJsonValue(QJsonObject{}), false},
          std::pair{QJsonValue(QStringLiteral("qinda-dark")), false}}) {
        root = original;
        root.insert(QStringLiteral("variants"), value);
        QCOMPARE(probe(root).ok, accepted);
    }
    // Schema v1 does not accept the v2 `variants` key.
    root = original;
    root.insert(QStringLiteral("schemaVersion"), 1);
    root.remove(QStringLiteral("radii"));
    QVERIFY(!probe(root).ok);
    // The round trip carries both keys exactly.
    const auto loaded = probe(original);
    QVERIFY(loaded.ok);
    const auto map = loaded.theme.toVariantMap();
    QCOMPARE(map.value(QStringLiteral("variants")).toMap().value(QStringLiteral("dark")).toString(),
             QStringLiteral("qinda-marigold-dark"));
    QCOMPARE(map.value(QStringLiteral("decoration")).toMap()
                 .value(QStringLiteral("containerTitleDoubleClick")).toString(),
             QStringLiteral("roll-up"));
}

// Each built-in color theme authors one of the qinda-icons families (the XDG
// directory names installed by x11-themes/qinda-icons). A family that is not
// installed resolves to QindaQt at run time (resolveIconTheme, ADR-0280).
void ThemeTests::everyBuiltInThemeNamesItsIconFamily()
{
    const QHash<QString, QString> expected{
        {QStringLiteral("qinda-dark"), QStringLiteral("QindaQt")},
        {QStringLiteral("qinda-light"), QStringLiteral("QindaQt")},
        {QStringLiteral("qinda-dusk"), QStringLiteral("QindaQt")},
        {QStringLiteral("qinda-bliss"), QStringLiteral("QindaNative")},
        {QStringLiteral("qinda-daylight"), QStringLiteral("QindaNative")},
        {QStringLiteral("qinda-macos"), QStringLiteral("QindaNative")},
        {QStringLiteral("qinda-high-contrast"), QStringLiteral("QindaNative")},
        {QStringLiteral("qinda-classic-grey"), QStringLiteral("QindaArcade")},
        {QStringLiteral("qinda-aurora"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-glass-dark"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-corner-teal-dark"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-corner-violet-dark"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-glass-light"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-slate"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-marigold-dark"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-neon-confluence"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-neon-confluence-day"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-neon-signal"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-neon-signal-day"), QStringLiteral("QindaFacet")},
        {QStringLiteral("qinda-graphite"), QStringLiteral("QindaContour")},
        {QStringLiteral("qinda-corner-teal"), QStringLiteral("QindaContour")},
        {QStringLiteral("qinda-paper"), QStringLiteral("QindaCopperplate")},
        {QStringLiteral("qinda-studio"), QStringLiteral("QindaCopperplate")},
        {QStringLiteral("qinda-marigold"), QStringLiteral("QindaKith")},
        {QStringLiteral("qinda-corner-violet"), QStringLiteral("QindaKith")},
        {QStringLiteral("qind-qompany"), QStringLiteral("QindaCopperplate")},
        {QStringLiteral("qind-qompany-seawall"), QStringLiteral("QindaCopperplate")},
        {QStringLiteral("qinda-urushi"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-urushi-washi"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-kinetica-night"), QStringLiteral("QindaOrbit")},
        {QStringLiteral("qinda-kinetica-press"), QStringLiteral("QindaOrbit")},
    };
    const auto results = ThemeLoader::fromDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes"));
    QCOMPARE(results.size(), expected.size());
    for (const auto &result : results) {
        QVERIFY2(result.ok, qPrintable(result.error));
        QVERIFY2(expected.contains(result.theme.id), qPrintable(result.theme.id));
        QCOMPARE(result.theme.iconTheme, expected.value(result.theme.id));
    }
}

QTEST_GUILESS_MAIN(ThemeTests)
#include "tst_themes.moc"

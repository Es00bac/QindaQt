// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/apps/settings_appearance/appearance_values.h"
#include "qindaqt/apps/settings_appearance/wallpaper_catalog.h"
#include "qindaqt/settings/settings_schema.h"

#include <QtTest>

using namespace QindaQt::Apps::SettingsAppearance;
using QindaQt::Settings::SettingValueType;
using QindaQt::Settings::SettingsSchema;

namespace {

QVariantMap validMap()
{
    return AppearanceValues{}.toVariantMap();
}

} // namespace

class AppearanceValuesTests final : public QObject {
    Q_OBJECT

private slots:
    void tokenRoundTripsCoverEveryEnumeratedValue();
    void decodeAcceptsCanonicalSchemaShapes();
    void decodeRejectsWrongTypesAndUnknownTokens();
    void validationRequiresInstalledThemesAndBounds();
    void scopedKeysMatchSchemaKeys();
    void iconThemeDefaultsAndIdentifiers();
    void densityDefaultsDecodesAndMatchesSchema();
    void wallpaperChoicesDecodeTolerantlyAndRoundTrip();
    void chromeTokensMatchTheirSchemaDefinitions();
    void titleBarOptionsDecodeStrictlyAndRoundTrip();
    void bundledWallpaperCatalogIsOrderedAndDeduplicated();
    void chromeArrangementTokensDecodeStrictlyAndRoundTrip();
};

// ADR-0456: density defaults to "standard" (today's layout), decodes only the
// four tokens, and its schema entry carries the same enum and default.
void AppearanceValuesTests::densityDefaultsDecodesAndMatchesSchema()
{
    auto values = validMap();
    const QString key = QString(AppearanceKeys::Density);
    QCOMPARE(values.value(key).toString(), QStringLiteral("standard"));
    QCOMPARE(AppearanceValues{}.density, QStringLiteral("standard"));
    for (const QString &token : {QStringLiteral("compact"), QStringLiteral("standard"),
                                 QStringLiteral("comfortable"), QStringLiteral("spacious")}) {
        values.insert(key, token);
        const auto decoded = AppearanceValues::fromVariantMap(values);
        QVERIFY2(decoded.has_value(), qPrintable(token));
        QCOMPARE(decoded->density, token);
        QCOMPARE(decoded->toVariantMap(), values);
    }
    values.insert(key, QStringLiteral("gigantic"));
    QVERIFY(!AppearanceValues::fromVariantMap(values));
    values.insert(key, 2);
    QVERIFY(!AppearanceValues::fromVariantMap(values));
    AppearanceValues bad;
    bad.density = QStringLiteral("gigantic");
    QVERIFY(!validateAppearanceDraft(bad, {QStringLiteral("qinda-dark")}).valid);

    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    const auto *definition = schema->definition(key);
    QVERIFY(definition != nullptr);
    QVERIFY(definition->type == SettingValueType::String);
    QCOMPARE(definition->defaultValue.toString(), QStringLiteral("standard"));
    QCOMPARE(definition->allowedValues,
             QStringList({QStringLiteral("compact"), QStringLiteral("standard"),
                          QStringLiteral("comfortable"), QStringLiteral("spacious")}));
    QVERIFY(AppearanceKeys::scopedKeys().contains(key));
}

void AppearanceValuesTests::iconThemeDefaultsAndIdentifiers()
{
    auto values = validMap();
    QCOMPARE(values.value(QString(AppearanceKeys::IconTheme)).toString(), QString{});
    values.insert(QString(AppearanceKeys::IconTheme), QStringLiteral("QindaFacet"));
    const auto selected = AppearanceValues::fromVariantMap(values);
    QVERIFY(selected);
    QCOMPARE(selected->iconTheme, QStringLiteral("QindaFacet"));
    QCOMPARE(selected->toVariantMap(), values);
    values.insert(QString(AppearanceKeys::IconTheme), QStringLiteral("../outside"));
    QVERIFY(!AppearanceValues::fromVariantMap(values));
    values.insert(QString(AppearanceKeys::IconTheme), 7);
    QVERIFY(!AppearanceValues::fromVariantMap(values));
}

// ADR-0286: the whole-route decode never fails on the choices value; an
// absent or unreadable value reads as no choices (the model reports it), and
// a valid one survives the canonical wire round trip byte for byte.
void AppearanceValuesTests::wallpaperChoicesDecodeTolerantlyAndRoundTrip()
{
    using QindaQt::Services::WallpaperAssignments::WallpaperAssignments;
    auto values = validMap();
    const QString key = QString(AppearanceKeys::WallpaperAssignments);
    QCOMPARE(values.value(key).toMap(), QVariantMap{});

    WallpaperAssignments choices;
    QCOMPARE(int(choices.set(QStringLiteral("edid:00112233445566778899aabbccddeeff"), QString(),
                             QStringLiteral("qindaqt:neon-harbor"))),
             0);
    QCOMPARE(int(choices.set(QString(), QStringLiteral("desktop-2"), QString())), 0);
    values.insert(key, WallpaperAssignments::encodeSettingsValue(choices));
    const auto decoded = AppearanceValues::fromVariantMap(values);
    QVERIFY(decoded.has_value());
    QCOMPARE(decoded->wallpaperAssignments, choices);
    QCOMPARE(decoded->toVariantMap(), values);

    values.insert(key, QVariantMap{{QStringLiteral("version"), 9}});
    const auto unreadable = AppearanceValues::fromVariantMap(values);
    QVERIFY(unreadable.has_value());
    QVERIFY(unreadable->wallpaperAssignments.isEmpty());
    values.remove(key);
    const auto absent = AppearanceValues::fromVariantMap(values);
    QVERIFY(absent.has_value());
    QVERIFY(absent->wallpaperAssignments.isEmpty());
}

void AppearanceValuesTests::tokenRoundTripsCoverEveryEnumeratedValue()
{
    for (const auto scheme : {ColorSchemePreference::System,
                              ColorSchemePreference::Light,
                              ColorSchemePreference::Dark}) {
        QCOMPARE(colorSchemeFromToken(colorSchemeToken(scheme)), scheme);
    }
    for (const auto mode : {WallpaperMode::Scaled, WallpaperMode::Centered,
                            WallpaperMode::Tiled}) {
        QCOMPARE(wallpaperModeFromToken(wallpaperModeToken(mode)), mode);
    }
    for (const auto hinting : {FontHinting::None, FontHinting::Slight,
                               FontHinting::Medium, FontHinting::Full}) {
        QCOMPARE(fontHintingFromToken(fontHintingToken(hinting)), hinting);
    }
    for (const auto order : {SubpixelOrder::None, SubpixelOrder::Rgb,
                             SubpixelOrder::Bgr, SubpixelOrder::Vrgb,
                             SubpixelOrder::Vbgr}) {
        QCOMPARE(subpixelOrderFromToken(subpixelOrderToken(order)), order);
    }
    QCOMPARE(colorSchemeFromToken(QStringLiteral("sepia")), std::nullopt);
    QCOMPARE(wallpaperModeFromToken(QStringLiteral("zoom")), std::nullopt);
    QCOMPARE(fontHintingFromToken(QStringLiteral("extreme")), std::nullopt);
    QCOMPARE(subpixelOrderFromToken(QStringLiteral("crt")), std::nullopt);
}

void AppearanceValuesTests::decodeAcceptsCanonicalSchemaShapes()
{
    auto values = validMap();
    values[QLatin1String(AppearanceKeys::FontPointSize)] = 12; // integer form
    values[QLatin1String(AppearanceKeys::UiScale)] = 1.5;

    const auto decoded =
        AppearanceValues::fromVariantMap(values);
    QVERIFY(decoded.has_value());
    QCOMPARE(decoded->fontPointSize, 12.0);
    QCOMPARE(decoded->uiScale, 1.5);
    QCOMPARE(decoded->colorScheme, ColorSchemePreference::System);
    QCOMPARE(decoded->fontHinting, FontHinting::Slight);

    // Round trip through the canonical wire shape is stable.
    const auto reparsed =
        AppearanceValues::fromVariantMap(decoded->toVariantMap());
    QVERIFY(reparsed.has_value());
    QVERIFY(*reparsed == *decoded);
}

void AppearanceValuesTests::decodeRejectsWrongTypesAndUnknownTokens()
{
    QString error;

    auto values = validMap();
    values[QLatin1String(AppearanceKeys::Theme)] = 7;
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::Theme)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::Theme)] = QString{};
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::Theme)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::FontFamily)] = QString{};
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::FontFamily)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::FontMonospaceFamily)] = QString{};
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::FontMonospaceFamily)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::ColorScheme)] =
        QStringLiteral("sepia");
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::ColorScheme)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::FontAntialiasing)] =
        QStringLiteral("yes");
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::FontAntialiasing)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::FontPointSize)] = 72.0;
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::FontPointSize)));

    values = validMap();
    values[QLatin1String(AppearanceKeys::UiScale)] = 0.25;
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::UiScale)));

    values = validMap();
    values.remove(QLatin1String(AppearanceKeys::WallpaperMode));
    QVERIFY(!AppearanceValues::fromVariantMap(values, &error).has_value());
    QVERIFY(error.contains(QLatin1String(AppearanceKeys::WallpaperMode)));
}

void AppearanceValuesTests::validationRequiresInstalledThemesAndBounds()
{
    const QSet<QString> installed{QStringLiteral("qinda-dark"),
                                  QStringLiteral("qinda-light")};

    AppearanceValues values;
    values.themeId = QStringLiteral("qinda-light");
    const auto valid = validateAppearanceDraft(values, installed);
    QVERIFY(valid.valid);
    QVERIFY(valid.fieldErrors.isEmpty());

    values.themeId = QStringLiteral("ghost-theme");
    auto result = validateAppearanceDraft(values, installed);
    QVERIFY(!result.valid);
    QVERIFY(result.fieldErrors.value(QLatin1String(AppearanceKeys::Theme))
                .toString()
                .contains(QStringLiteral("not installed")));

    values.themeId.clear();
    result = validateAppearanceDraft(values, installed);
    QVERIFY(!result.valid);
    QVERIFY(result.fieldErrors.contains(QLatin1String(AppearanceKeys::Theme)));

    values.fontFamily.clear();
    result = validateAppearanceDraft(values, installed);
    QVERIFY(result.fieldErrors.contains(
        QLatin1String(AppearanceKeys::FontFamily)));

    values.fontFamily = QStringLiteral("Inter");
    values.fontMonospaceFamily = QStringLiteral("Missing Mono");
    result = validateAppearanceDraft(values, installed,
                                     {QStringLiteral("Liberation Mono")});
    QVERIFY(result.fieldErrors.value(QLatin1String(AppearanceKeys::FontMonospaceFamily))
                .toString().contains(QStringLiteral("not installed")));
    values.fontMonospaceFamily = QStringLiteral("Liberation Mono");
    result = validateAppearanceDraft(values, installed,
                                     {QStringLiteral("Liberation Mono")});
    QVERIFY(!result.fieldErrors.contains(QLatin1String(AppearanceKeys::FontMonospaceFamily)));
    values.fontPointSize = 40.0;
    result = validateAppearanceDraft(values, installed);
    QVERIFY(result.fieldErrors.contains(
        QLatin1String(AppearanceKeys::FontPointSize)));

    values.fontPointSize = 12.0;
    values.uiScale = 4.0;
    result = validateAppearanceDraft(values, installed);
    QVERIFY(result.fieldErrors.contains(QLatin1String(AppearanceKeys::UiScale)));
}

void AppearanceValuesTests::scopedKeysMatchSchemaKeys()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"),
        nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));

    // AGENT-GUARD: Read the shipped schema rather than comparing a hand-made
    // list with itself. Every client-scoped key must be defined by the
    // authority that will validate its optimistic commits.
    const auto keys = AppearanceKeys::scopedKeys();
    // Thirteen appearance keys (ADR-0456 added density) plus the chrome arrangement keys (ADR-0129), the
    // two decoration document choices (ADR-0207), the two maximized title-bar
    // options (ADR-0463), the two accessibility switches the route offers
    // (ADR-0206), and the per-display/per-desktop wallpaper choices (ADR-0286).
    QCOMPARE(keys.size(), 13 + QindaQt::Decoration::ChromePreferences::settingsKeys().size()
                              + QindaQt::Decoration::ChromePreferences::decorationKeys().size()
                              + QindaQt::Decoration::ChromePreferences::maximizedTitleKeys().size()
                              + 2 + 1);
    QCOMPARE(QindaQt::Decoration::ChromePreferences::maximizedTitleKeys().size(), 2);
    QCOMPARE(keys.constLast(), QString(AppearanceKeys::WallpaperAssignments));
    const auto *choices = schema->definition(QString(AppearanceKeys::WallpaperAssignments));
    QVERIFY(choices != nullptr);
    QVERIFY(choices->type == SettingValueType::Object);
    QCOMPARE(choices->defaultValue.toMap(), QVariantMap{});
    QVERIFY(keys.contains(QStringLiteral("accessibility.reducedTransparency")));
    QVERIFY(keys.contains(QStringLiteral("accessibility.reducedMotion")));
    QVERIFY(keys.contains(QLatin1String(AppearanceKeys::FontMonospaceFamily)));
    QCOMPARE(QindaQt::Decoration::ChromePreferences::decorationKeys().size(), 2);
    for (const QString &key : keys) {
        QVERIFY2(schema->definition(key) != nullptr, qPrintable(key));
    }
    QVERIFY(!keys.contains(QStringLiteral("appearance.accentColor")));

    const auto *mono = schema->definition(QLatin1String(AppearanceKeys::FontMonospaceFamily));
    QVERIFY(mono != nullptr);
    QVERIFY(mono->type == SettingValueType::String);
    QCOMPARE(mono->defaultValue.toString(), QStringLiteral("Noto Sans Mono"));

    const auto *scheme = schema->definition(
        QLatin1String(AppearanceKeys::ColorScheme));
    QVERIFY(scheme != nullptr);
    QVERIFY(scheme->type == SettingValueType::String);
    QCOMPARE(scheme->defaultValue.toString(), QStringLiteral("system"));
    QCOMPARE(scheme->allowedValues,
             QStringList({QStringLiteral("system"), QStringLiteral("light"),
                          QStringLiteral("dark")}));

    const auto *wallpaperMode = schema->definition(
        QLatin1String(AppearanceKeys::WallpaperMode));
    QVERIFY(wallpaperMode != nullptr);
    QVERIFY(wallpaperMode->type == SettingValueType::String);
    QCOMPARE(wallpaperMode->defaultValue.toString(), QStringLiteral("scaled"));
    QCOMPARE(wallpaperMode->allowedValues,
             QStringList({QStringLiteral("scaled"), QStringLiteral("centered"),
                          QStringLiteral("tiled")}));

    const auto *uiScale = schema->definition(
        QLatin1String(AppearanceKeys::UiScale));
    QVERIFY(uiScale != nullptr);
    QVERIFY(uiScale->type == SettingValueType::Number);
    QCOMPARE(uiScale->defaultValue.toDouble(), 1.0);
    QVERIFY(uiScale->minimum.has_value());
    QVERIFY(uiScale->maximum.has_value());
    QCOMPARE(*uiScale->minimum, 0.5);
    QCOMPARE(*uiScale->maximum, 3.0);
}


void AppearanceValuesTests::chromeTokensMatchTheirSchemaDefinitions()
{
    // AGENT-GUARD: ChromePreferences and the schema must offer the same
    // tokens with the same default for every chrome key, or the route would
    // offer values Settings1 rejects on commit (ADR-0129, ADR-0264).
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    for (const QString &key : QindaQt::Decoration::ChromePreferences::settingsKeys()) {
        const auto *definition = schema->definition(key);
        QVERIFY2(definition != nullptr, qPrintable(key));
        QVERIFY(definition->type == SettingValueType::String);
        const auto tokens = QindaQt::Decoration::ChromePreferences::tokens(key);
        QCOMPARE(QSet<QString>(definition->allowedValues.cbegin(),
                               definition->allowedValues.cend()),
                 QSet<QString>(tokens.cbegin(), tokens.cend()));
        QCOMPARE(definition->defaultValue.toString(), tokens.constFirst());
    }
}

void AppearanceValuesTests::titleBarOptionsDecodeStrictlyAndRoundTrip()
{
    QVariantMap map = AppearanceValues{}.toVariantMap();
    // Defaults reproduce the shipped chrome and double-click (ADR-0264).
    QCOMPARE(map.value(QStringLiteral("appearance.windowButtonSize")).toString(),
             QStringLiteral("theme"));
    QCOMPARE(map.value(QStringLiteral("appearance.windowRollUpButton")).toString(),
             QStringLiteral("hidden"));
    // ADR-0281: the container double-click defaults to the theme's.
    QCOMPARE(map.value(QStringLiteral("appearance.containerTitleDoubleClick")).toString(),
             QStringLiteral("theme"));

    map.insert(QStringLiteral("appearance.windowButtonStyle"), QStringLiteral("blue-tiles"));
    map.insert(QStringLiteral("appearance.containerButtonStyle"), QStringLiteral("chunky"));
    map.insert(QStringLiteral("appearance.windowTitleHeight"), QStringLiteral("compact"));
    map.insert(QStringLiteral("appearance.windowAppIcon"), QStringLiteral("shown"));
    map.insert(QStringLiteral("appearance.windowTitleDoubleClick"), QStringLiteral("minimize"));
    map.insert(QStringLiteral("appearance.containerButtonSpacing"), QStringLiteral("roomy"));
    map.insert(QStringLiteral("appearance.containerTitleDoubleClick"), QStringLiteral("roll-up"));
    const auto decoded = AppearanceValues::fromVariantMap(map);
    QVERIFY(decoded.has_value());
    QCOMPARE(decoded->chrome.windowButtonStyle, QStringLiteral("blue-tiles"));
    QCOMPARE(decoded->chrome.containerButtonStyle, QStringLiteral("chunky"));
    QCOMPARE(decoded->chrome.windowTitleHeight, QStringLiteral("compact"));
    QCOMPARE(decoded->chrome.windowAppIcon, QStringLiteral("shown"));
    QCOMPARE(decoded->chrome.windowTitleDoubleClick, QStringLiteral("minimize"));
    QCOMPARE(decoded->chrome.containerButtonSpacing, QStringLiteral("roomy"));
    QCOMPARE(decoded->chrome.containerTitleDoubleClick, QStringLiteral("roll-up"));
    QCOMPARE(decoded->toVariantMap(), map);

    // Strict decode: an unknown token or a missing option fails, naming it.
    QString error;
    QVariantMap unknown = map;
    unknown.insert(QStringLiteral("appearance.windowCornerRadius"), QStringLiteral("round"));
    QVERIFY(!AppearanceValues::fromVariantMap(unknown, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("appearance.windowCornerRadius")));
    QVariantMap missing = map;
    missing.remove(QStringLiteral("appearance.containerButtonSize"));
    QVERIFY(!AppearanceValues::fromVariantMap(missing, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("appearance.containerButtonSize")));
}

void AppearanceValuesTests::bundledWallpaperCatalogIsOrderedAndDeduplicated()
{
    QTemporaryDir first;
    QTemporaryDir second;
    QVERIFY(first.isValid());
    QVERIFY(second.isValid());
    auto touch = [](const QString &path) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("png"), 3);
    };
    touch(first.filePath(QStringLiteral("jade-fold.png")));
    // A same-basename alternative format loses to the priority format, so
    // one qindaqt: identity never resolves to two different files.
    touch(first.filePath(QStringLiteral("jade-fold.jpg")));
    touch(first.filePath(QStringLiteral("not-an-image.jpg")));
    touch(first.filePath(QStringLiteral("paper-moon.webp")));
    touch(first.filePath(QStringLiteral("notes.txt")));
    touch(second.filePath(QStringLiteral("jade-fold.png")));
    touch(second.filePath(QStringLiteral("ink-tide.png")));

    const QVariantList entries = discoverBundledWallpapers(
        {first.path(), second.path(), QStringLiteral("/missing")});
    QCOMPARE(entries.size(), 4);
    QCOMPARE(entries.at(0).toMap().value(QStringLiteral("name")).toString(),
             QStringLiteral("Jade fold"));
    QCOMPARE(entries.at(0).toMap().value(QStringLiteral("path")).toString(),
             first.filePath(QStringLiteral("jade-fold.png")));
    QCOMPARE(entries.at(0).toMap().value(QStringLiteral("previewUrl")).toUrl(),
             QUrl::fromLocalFile(first.filePath(QStringLiteral("jade-fold.png"))));
    QCOMPARE(entries.at(0).toMap().value(QStringLiteral("value")).toString(),
             QStringLiteral("qindaqt:jade-fold"));
    // Chooser formats beyond PNG are bundled identities too (jpg/jpeg/webp/
    // bmp); non-images stay excluded.
    QCOMPARE(entries.at(1).toMap().value(QStringLiteral("name")).toString(),
             QStringLiteral("Not an image"));
    QCOMPARE(entries.at(1).toMap().value(QStringLiteral("value")).toString(),
             QStringLiteral("qindaqt:not-an-image"));
    QCOMPARE(entries.at(1).toMap().value(QStringLiteral("previewUrl")).toUrl(),
             QUrl::fromLocalFile(first.filePath(QStringLiteral("not-an-image.jpg"))));
    QCOMPARE(entries.at(2).toMap().value(QStringLiteral("value")).toString(),
             QStringLiteral("qindaqt:paper-moon"));
    QCOMPARE(entries.at(2).toMap().value(QStringLiteral("previewUrl")).toUrl(),
             QUrl::fromLocalFile(first.filePath(QStringLiteral("paper-moon.webp"))));
    QSet<QString> identities;
    for (const auto &entry : entries) {
        identities.insert(entry.toMap().value(QStringLiteral("value")).toString());
    }
    QCOMPARE(identities.size(), entries.size());
    QCOMPARE(entries.at(3).toMap().value(QStringLiteral("name")).toString(),
             QStringLiteral("Ink tide"));
}

void AppearanceValuesTests::chromeArrangementTokensDecodeStrictlyAndRoundTrip()
{
    QVariantMap map = AppearanceValues{}.toVariantMap();
    // Defaults reproduce the shipped chrome for both sets (ADR-0129).
    QCOMPARE(map.value(QStringLiteral("appearance.windowButtonStyle")).toString(),
             QStringLiteral("theme"));
    QCOMPARE(map.value(QStringLiteral("appearance.windowButtons")).toString(),
             QStringLiteral("all"));
    QCOMPARE(map.value(QStringLiteral("appearance.containerTabOrder")).toString(),
             QStringLiteral("theme"));

    map.insert(QStringLiteral("appearance.windowButtonSide"), QStringLiteral("right"));
    map.insert(QStringLiteral("appearance.containerTabOrder"), QStringLiteral("right-to-left"));
    const auto decoded = AppearanceValues::fromVariantMap(map);
    QVERIFY(decoded.has_value());
    QCOMPARE(decoded->chrome.windowButtonSide, QStringLiteral("right"));
    QCOMPARE(decoded->chrome.containerTabOrder, QStringLiteral("right-to-left"));
    QCOMPARE(decoded->toVariantMap(), map);

    QVariantMap unknown = map;
    unknown.insert(QStringLiteral("appearance.windowButtons"), QStringLiteral("sideways"));
    QString error;
    QVERIFY(!AppearanceValues::fromVariantMap(unknown, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("appearance.windowButtons")));
    QVariantMap mistyped = map;
    mistyped.insert(QStringLiteral("appearance.containerButtonGlyphs"), 1);
    QVERIFY(!AppearanceValues::fromVariantMap(mistyped).has_value());

    // Decoration document choices default to the theme's pairing and accept
    // any well-formed document id; an empty or malformed id is rejected.
    QCOMPARE(map.value(QStringLiteral("appearance.windowDecoration")).toString(),
             QStringLiteral("theme"));
    QVariantMap paired = map;
    paired.insert(QStringLiteral("appearance.windowDecoration"), QStringLiteral("luna-classic"));
    paired.insert(QStringLiteral("appearance.containerDecoration"), QStringLiteral("glass"));
    const auto decodedPairing = AppearanceValues::fromVariantMap(paired);
    QVERIFY(decodedPairing.has_value());
    QCOMPARE(decodedPairing->chrome.windowDecoration, QStringLiteral("luna-classic"));
    QCOMPARE(decodedPairing->chrome.containerDecoration, QStringLiteral("glass"));
    QCOMPARE(decodedPairing->toVariantMap(), paired);
    QVariantMap malformed = map;
    malformed.insert(QStringLiteral("appearance.windowDecoration"), QStringLiteral("../etc"));
    QVERIFY(!AppearanceValues::fromVariantMap(malformed, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("appearance.windowDecoration")));

    // The accessibility switches decode strictly as Booleans and round trip.
    QCOMPARE(map.value(QStringLiteral("accessibility.reducedTransparency")).toBool(), false);
    QVariantMap flattened = map;
    flattened.insert(QStringLiteral("accessibility.reducedTransparency"), true);
    flattened.insert(QStringLiteral("accessibility.reducedMotion"), true);
    const auto decodedFlat = AppearanceValues::fromVariantMap(flattened);
    QVERIFY(decodedFlat.has_value());
    QVERIFY(decodedFlat->reducedTransparency);
    QVERIFY(decodedFlat->reducedMotion);
    QCOMPARE(decodedFlat->toVariantMap(), flattened);
    QVariantMap stringy = map;
    stringy.insert(QStringLiteral("accessibility.reducedMotion"), QStringLiteral("true"));
    QVERIFY(!AppearanceValues::fromVariantMap(stringy, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("accessibility.reducedMotion")));
}

QTEST_GUILESS_MAIN(AppearanceValuesTests)
#include "tst_appearance_values.moc"

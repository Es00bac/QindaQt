// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/settings/settings_schema.h"

#include <QSet>
#include <QtTest>

#include <limits>

using namespace QindaQt::Settings;

class SettingsSchemaTests final : public QObject {
    Q_OBJECT

private slots:
    void loadsBuiltInSchemaWithEveryDomain();
    void rejectsMismatchedDomainAndDuplicateKey();
    void validatesTypesBoundsAndEnums();
    void normalizesJsonNumericDefaults();
    void canonicalizesRecursiveObjectValues();
    void rejectsObjectTextThatCannotRoundTripLosslessly();
    void doNotDisturbDefaultsToDisabled();
    void nightLightKeysMatchBoundedPublicValues();
    void rejectsAnUnsupportedSchemaVersion();
    void dropsUndefinableEntriesOnlyWhenAsked();
};

void SettingsSchemaTests::loadsBuiltInSchemaWithEveryDomain()
{
    ValidationResult validation;
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), &validation, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    QVERIFY(validation.isValid());
    QCOMPARE(schema->systemDefaults().size(), schema->definitions().size());
    QVERIFY(schema->definitions().size() >= 35);

    QSet<QString> domains;
    for (const auto &definition : schema->definitions()) {
        domains.insert(toString(definition.domain));
    }
    const QSet<QString> expected{QStringLiteral("appearance"),
                                 QStringLiteral("fonts"),
                                 QStringLiteral("displays"),
                                 QStringLiteral("input"),
                                 QStringLiteral("panels"),
                                 QStringLiteral("window-management"),
                                 QStringLiteral("accessibility"),
                                 QStringLiteral("services"),
                                 QStringLiteral("shell"),
                                 QStringLiteral("power"),
                                 QStringLiteral("lock")};
    // ADR-0467 retired keyring.lockOnScreenLock/keyring.lockAfterIdleMinutes, the
    // only keys of the keyring domain; its enum ordinal stays reserved.
    QCOMPARE(domains, expected);
}

void SettingsSchemaTests::rejectsMismatchedDomainAndDuplicateKey()
{
    constexpr auto invalid = R"json({
      "schemaVersion": 2,
      "settings": [
        {"key":"appearance.theme","domain":"appearance","type":"string","default":"dark"},
        {"key":"appearance.theme","domain":"appearance","type":"string","default":"light"},
        {"key":"fonts.family","domain":"appearance","type":"string","default":"Sans"}
      ]
    })json";

    ValidationResult validation;
    QString error;
    const auto schema = SettingsSchema::fromJson(invalid, QStringLiteral("fixture"), &validation, &error);
    QVERIFY(!schema.has_value());
    QVERIFY(!validation.isValid());
    QVERIFY(error.contains(QStringLiteral("key prefix")));
    QVERIFY(error.contains(QStringLiteral("repeated")));
}

void SettingsSchemaTests::validatesTypesBoundsAndEnums()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));

    QVERIFY(schema->validateValue(QStringLiteral("appearance.blurEnabled"), false).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("appearance.blurEnabled"), 0).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("fonts.pointSize"), 72.0).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("fonts.hinting"), QStringLiteral("extreme")).isValid());
    for (const auto &shape : {QStringLiteral("theme"), QStringLiteral("full-width"), QStringLiteral("tab")})
        QVERIFY(schema->validateValue(QStringLiteral("appearance.windowTitleShape"), shape).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("appearance.windowTitleShape"), QStringLiteral("arbitrary-shape")).isValid());
    // ADR-0463: both maximized title-bar options take exactly two tokens.
    for (const auto &key : {QStringLiteral("appearance.windowMaximizedTitleBar"),
                            QStringLiteral("appearance.containerMaximizedTitleBar")}) {
        QVERIFY(schema->validateValue(key, QStringLiteral("shown")).isValid());
        QVERIFY(schema->validateValue(key, QStringLiteral("auto-hide")).isValid());
        QVERIFY(!schema->validateValue(key, QStringLiteral("hidden")).isValid());
        QCOMPARE(schema->definition(key)->defaultValue.toString(), QStringLiteral("shown"));
    }
    QVERIFY(!schema->validateValue(QStringLiteral("unknown.key"), true).isValid());
}

void SettingsSchemaTests::normalizesJsonNumericDefaults()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));

    const auto integer = schema->systemDefaults().value(QStringLiteral("panels.autoHideDelayMs"));
    const auto number = schema->systemDefaults().value(QStringLiteral("fonts.pointSize"));
    QCOMPARE(integer.metaType().id(), QMetaType::LongLong);
    QCOMPARE(integer.toLongLong(), 250);
    QCOMPARE(number.metaType().id(), QMetaType::Double);
    QCOMPARE(number.toDouble(), 10.0);
}

void SettingsSchemaTests::canonicalizesRecursiveObjectValues()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));

    const QVariantMap input{
        {QStringLiteral("null"), QVariant::fromValue(nullptr)},
        {QStringLiteral("signedMinimum"), QVariant::fromValue(std::numeric_limits<qint64>::min())},
        {QStringLiteral("unsignedInRange"),
         QVariant::fromValue(quint64(std::numeric_limits<qint64>::max()))},
        {QStringLiteral("unsigned32"), QVariant::fromValue(std::numeric_limits<quint32>::max())},
        {QStringLiteral("integralDouble"), 42.0},
        {QStringLiteral("fraction"), 1.25},
        {QStringLiteral("array"),
         QVariantList{QVariant::fromValue(nullptr), QStringList{QStringLiteral("one")}}}};
    const auto normalized = schema->normalizedValue(QStringLiteral("displays.configuration"), input);
    QVERIFY(normalized.has_value());
    const QVariantMap object = normalized->toMap();
    QCOMPARE(object.value(QStringLiteral("null")).metaType().id(), QMetaType::Nullptr);
    QCOMPARE(object.value(QStringLiteral("signedMinimum")).metaType().id(), QMetaType::LongLong);
    QCOMPARE(object.value(QStringLiteral("signedMinimum")).toLongLong(),
             std::numeric_limits<qint64>::min());
    QCOMPARE(object.value(QStringLiteral("unsignedInRange")).metaType().id(), QMetaType::LongLong);
    QCOMPARE(object.value(QStringLiteral("unsignedInRange")).toLongLong(),
             std::numeric_limits<qint64>::max());
    QCOMPARE(object.value(QStringLiteral("unsigned32")).metaType().id(), QMetaType::LongLong);
    QCOMPARE(object.value(QStringLiteral("unsigned32")).toLongLong(),
             qint64(std::numeric_limits<quint32>::max()));
    QCOMPARE(object.value(QStringLiteral("integralDouble")).metaType().id(), QMetaType::LongLong);
    QCOMPARE(object.value(QStringLiteral("fraction")).metaType().id(), QMetaType::Double);
    const QVariantList array = object.value(QStringLiteral("array")).toList();
    QCOMPARE(array.at(0).metaType().id(), QMetaType::Nullptr);
    QCOMPARE(array.at(1).metaType().id(), QMetaType::QVariantList);

    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"),
        QVariantMap{{QStringLiteral("invalid"), QVariant{}}}).has_value());
    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"),
        QVariantMap{{QStringLiteral("tooWide"),
                     QVariant::fromValue(std::numeric_limits<quint64>::max())}}).has_value());
    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"),
        QVariantMap{{QStringLiteral("infinite"),
                     std::numeric_limits<double>::infinity()}}).has_value());
    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"),
        QVariantMap{{QStringLiteral("negativeInfinite"),
                     -std::numeric_limits<double>::infinity()}}).has_value());
    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"),
        QVariantMap{{QStringLiteral("nan"),
                     std::numeric_limits<double>::quiet_NaN()}}).has_value());
}

void SettingsSchemaTests::rejectsObjectTextThatCannotRoundTripLosslessly()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    const QString emoji = QString::fromUcs4(U"\U0001f642");
    const QString replacement(QChar::ReplacementCharacter);
    const QVariantMap valid{{emoji, replacement},
                            {replacement, emoji}};
    QVERIFY(schema->normalizedValue(QStringLiteral("displays.configuration"), valid).has_value());

    const QString loneHigh(1, QChar(0xd800));
    const QString loneLow(1, QChar(0xdc00));
    QString embeddedNul = QStringLiteral("ab");
    embeddedNul.insert(1, QChar::Null);
    for (const auto &invalid : {loneHigh, loneLow, embeddedNul}) {
        QVERIFY(!schema->normalizedValue(
            QStringLiteral("displays.configuration"),
            QVariantMap{{QStringLiteral("value"), invalid}}).has_value());
        QVariantMap invalidKey{{invalid, true}, {replacement, false}};
        QVERIFY(!schema->normalizedValue(
            QStringLiteral("displays.configuration"), invalidKey).has_value());
    }
    QVERIFY(!schema->normalizedValue(
        QStringLiteral("displays.configuration"), QVariantMap{{QString{}, true}}).has_value());
}

void SettingsSchemaTests::doNotDisturbDefaultsToDisabled()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    const auto *definition = schema->definition(QStringLiteral("services.doNotDisturb"));
    QVERIFY(definition != nullptr);
    QVERIFY(definition->domain == SettingDomain::Services);
    QVERIFY(definition->type == SettingValueType::Boolean);
    QCOMPARE(schema->systemDefaults().value(QStringLiteral("services.doNotDisturb")).toBool(), false);
    QVERIFY(schema->validateValue(QStringLiteral("services.doNotDisturb"), true).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("services.doNotDisturb"), QStringLiteral("on")).isValid());
}

void SettingsSchemaTests::nightLightKeysMatchBoundedPublicValues()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));

    const auto active = QStringLiteral("display.nightLight.active");
    const auto mode = QStringLiteral("display.nightLight.mode");
    const auto day = QStringLiteral("display.nightLight.dayTemperatureKelvin");
    const auto source = QStringLiteral("display.nightLight.scheduleSource");
    const auto sunrise = QStringLiteral("display.nightLight.sunriseStart");
    const auto outputs = QStringLiteral("display.nightLight.disabledOutputs");
    const auto imported = QStringLiteral("display.nightLight.legacyImported");
    QCOMPARE(domainKeyPrefix(SettingDomain::Displays), QStringLiteral("displays"));
    QVERIFY(schema->definition(active)->domain == SettingDomain::Displays);
    QCOMPARE(schema->systemDefaults().value(active).toBool(), false);
    QCOMPARE(schema->systemDefaults().value(mode).toString(), QStringLiteral("DarkLight"));
    QCOMPARE(schema->systemDefaults().value(day).toLongLong(), 6500);
    QCOMPARE(schema->systemDefaults().value(source).toString(), QStringLiteral("Location"));
    QCOMPARE(schema->systemDefaults().value(sunrise).toString(), QStringLiteral("06:00:00"));
    QCOMPARE(schema->systemDefaults().value(outputs).metaType().id(), QMetaType::QStringList);
    QVERIFY(schema->definition(imported)->domain == SettingDomain::Displays);
    QCOMPARE(schema->systemDefaults().value(imported).toBool(), false);

    QVERIFY(schema->validateValue(mode, QStringLiteral("Constant")).isValid());
    QVERIFY(!schema->validateValue(mode, QStringLiteral("Automatic")).isValid());
    QVERIFY(schema->validateValue(day, 1000).isValid());
    QVERIFY(!schema->validateValue(day, 995).isValid());
    QVERIFY(schema->validateValue(QStringLiteral("display.nightLight.transitionSeconds"), 7200).isValid());
    QVERIFY(!schema->validateValue(QStringLiteral("display.nightLight.transitionSeconds"), 7201).isValid());
    QVERIFY(schema->validateValue(outputs, QStringList{QStringLiteral("output-id")}).isValid());
    QVERIFY(!schema->validateValue(outputs, QStringLiteral("output-id")).isValid());

}

void SettingsSchemaTests::rejectsAnUnsupportedSchemaVersion()
{
    QString error;
    const auto active = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v1.json"), nullptr, &error);
    QVERIFY(!active.has_value());
    QVERIFY(error.contains(QStringLiteral("unsupported schemaVersion 1")));
    const auto legacy = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v1.json"), nullptr, &error, 1);
    QVERIFY2(legacy.has_value(), qPrintable(error));
    QVERIFY(legacy->definition(QStringLiteral("services.doNotDisturb")) == nullptr);
}

void SettingsSchemaTests::dropsUndefinableEntriesOnlyWhenAsked()
{
    QString error;
    const auto schema = SettingsSchema::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"), nullptr, &error);
    QVERIFY2(schema.has_value(), qPrintable(error));
    const QVariantMap layer{{QStringLiteral("services.doNotDisturb"), true},
                            {QStringLiteral("services.fromANewerBuild"), false},
                            {QStringLiteral("windowManagement.snapDistance"), 999}};

    ValidationResult strict;
    QVERIFY(!schema->normalizedLayer(layer, &strict).has_value());
    QCOMPARE(strict.issues().size(), 2);

    ValidationResult dropped;
    const auto kept = schema->normalizedLayerDroppingInvalid(layer, &dropped);
    QCOMPARE(kept.size(), 1);
    QCOMPARE(kept.value(QStringLiteral("services.doNotDisturb")).toBool(), true);
    QCOMPARE(dropped.issues().size(), 2);
    QStringList codes;
    for (const auto &issue : dropped.issues()) {
        codes.append(issue.code);
    }
    codes.sort();
    QCOMPARE(codes, (QStringList{QStringLiteral("invalid-value"), QStringLiteral("unknown-key")}));
}

QTEST_GUILESS_MAIN(SettingsSchemaTests)
#include "tst_settings_schema.moc"

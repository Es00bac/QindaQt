// SPDX-License-Identifier: GPL-3.0-or-later
// Interface density (ADR-0456): factor table, space grid, Tokens.size, the
// facade's density state, and the frozen public layouts that separately
// packaged apps depend on.
#include "qindaqt/design_tokens/accessibility_inputs.h"
#include "qindaqt/design_tokens/density.h"
#include "qindaqt/design_tokens/token_facade.h"
#include "qindaqt/themes/theme_loader.h"
#include "qindaqt/themes/theme_spec.h"

#include <QSignalSpy>
#include <QtTest>

#include <cstddef>

using namespace QindaQt::DesignTokens;
using namespace QindaQt::Themes;

namespace {

template <typename T, typename M>
std::ptrdiff_t offsetOf(const T &object, const M &member)
{
    return reinterpret_cast<const char *>(&member) - reinterpret_cast<const char *>(&object);
}

ThemeSpec builtIn()
{
    const auto result = ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-dark.json"));
    if (!result.ok) {
        qFatal("built-in theme fixture failed: %s", qPrintable(result.error));
    }
    return result.theme;
}

} // namespace

class DensityTests final : public QObject {
    Q_OBJECT

private slots:
    void factorsAndNormalization();
    void standardReproducesTodaysLiterals();
    void sizeFollowsDensityAndTextSize();
    void spaceGridScales();
    void facadePublishesSpaceAndSize();
    void facadeDensityBeforePublishAndDefault();
    void frozenLayoutsMatchBase();
};

void DensityTests::factorsAndNormalization()
{
    QCOMPARE(Density::factor(QStringLiteral("compact")), 0.85);
    QCOMPARE(Density::factor(QStringLiteral("standard")), 1.0);
    QCOMPARE(Density::factor(QStringLiteral("comfortable")), 1.15);
    QCOMPARE(Density::factor(QStringLiteral("spacious")), 1.3);
    QCOMPARE(Density::factor(QStringLiteral("bogus")), 1.0);
    QVERIFY(!Density::isKnown(QStringLiteral("")));
    QCOMPARE(Density::normalized(QStringLiteral("bogus")), QStringLiteral("standard"));
    QCOMPARE(QString::fromLatin1(Density::defaultId), QStringLiteral("standard"));
}

void DensityTests::standardReproducesTodaysLiterals()
{
    const QVariantMap size = Density::sizeMetrics(QStringLiteral("standard"), 10.0);
    QCOMPARE(size.value(QStringLiteral("control")).toDouble(), 40.0);
    QCOMPARE(size.value(QStringLiteral("compactControl")).toDouble(), 32.0);
    QCOMPARE(size.value(QStringLiteral("row")).toDouble(), 32.0);
    QCOMPARE(size.value(QStringLiteral("icon")).toDouble(), 16.0);
    QCOMPARE(size.value(QStringLiteral("largeIcon")).toDouble(), 24.0);
    // Smaller text than the reference never shrinks controls below today's.
    QCOMPARE(Density::sizeMetrics(QStringLiteral("standard"), 6.0), size);
}

void DensityTests::sizeFollowsDensityAndTextSize()
{
    const QVariantMap compact = Density::sizeMetrics(QStringLiteral("compact"), 10.0);
    QCOMPARE(compact.value(QStringLiteral("control")).toDouble(), 34.0);
    QCOMPARE(compact.value(QStringLiteral("compactControl")).toDouble(), 27.0);
    const QVariantMap spacious = Density::sizeMetrics(QStringLiteral("spacious"), 10.0);
    QCOMPARE(spacious.value(QStringLiteral("control")).toDouble(), 52.0);
    QCOMPARE(spacious.value(QStringLiteral("largeIcon")).toDouble(), 31.0);
    // 15 pt body at standard: x1.5.
    const QVariantMap large = Density::sizeMetrics(QStringLiteral("standard"), 15.0);
    QCOMPARE(large.value(QStringLiteral("control")).toDouble(), 60.0);
    QCOMPARE(large.value(QStringLiteral("icon")).toDouble(), 24.0);
}

void DensityTests::spaceGridScales()
{
    const QVariantMap grid{{QStringLiteral("1"), 2.0}, {QStringLiteral("3"), 8.0},
                           {QStringLiteral("6"), 24.0}};
    QCOMPARE(Density::scaledSpace(grid, QStringLiteral("standard")), grid);
    const QVariantMap compact = Density::scaledSpace(grid, QStringLiteral("compact"));
    QCOMPARE(compact.value(QStringLiteral("3")).toDouble(), 8.0 * 0.85);
    const QVariantMap spacious = Density::scaledSpace(grid, QStringLiteral("spacious"));
    QCOMPARE(spacious.value(QStringLiteral("6")).toDouble(), 24.0 * 1.3);
}

void DensityTests::facadePublishesSpaceAndSize()
{
    TokenFacade facade;
    QString error;
    QVERIFY2(facade.publish(builtIn(), AccessibilityInputs{}, &error), qPrintable(error));
    QCOMPARE(facade.space().value(QStringLiteral("3")).toDouble(), 8.0);
    QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 40.0);
    const qulonglong generation = facade.generation();
    QSignalSpy changed(&facade, &TokenFacade::tokensChanged);
    facade.setDensity(QStringLiteral("spacious"));
    QCOMPARE(changed.count(), 1);
    QVERIFY(facade.generation() > generation);
    QCOMPARE(facade.space().value(QStringLiteral("3")).toDouble(), 8.0 * 1.3);
    QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 52.0);
    // An unchanged density is not a new generation.
    facade.setDensity(QStringLiteral("spacious"));
    QCOMPARE(changed.count(), 1);
    // Text size composes: 20 pt body doubles the 1.3-scaled metrics.
    AccessibilityInputs large;
    large.basePointSize = 20.0;
    QVERIFY2(facade.publish(builtIn(), large, &error), qPrintable(error));
    QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 104.0);
    // A hostile id means standard.
    facade.setDensity(QStringLiteral("nonsense"));
    QCOMPARE(facade.density(), QStringLiteral("standard"));
    QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 80.0);
}

void DensityTests::facadeDensityBeforePublishAndDefault()
{
    TokenFacade facade;
    QCOMPARE(facade.density(), QStringLiteral("standard"));
    QVERIFY(facade.size().isEmpty());
    facade.setDensity(QStringLiteral("compact"));
    QString error;
    QVERIFY2(facade.publish(builtIn(), AccessibilityInputs{}, &error), qPrintable(error));
    QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 34.0);
}

// AGENT-GUARD: These pin the public layouts of the structs that separately
// packaged apps (QindaOffice, QindaStudio, QindaWeb, removable media) compile
// against and pass to the shared libqindaqt_tokens_qml.so through
// TokenFacade::publish. Values are those of base commit 7a9117120. Changing
// any size or offset breaks every one of those apps at run time (desktop r55
// did this with one inserted ThemeSpec field) and requires bumping the
// desktop's SDK ABI sub-slot, SLOT="0/<sdk-abi>" (ADR-0459), so Portage
// rebuilds the := consumers. Add exported functions instead of fields.
void DensityTests::frozenLayoutsMatchBase()
{
    const AccessibilityInputs inputs;
    QCOMPARE(sizeof(AccessibilityInputs), std::size_t(24));
    QCOMPARE(offsetOf(inputs, inputs.basePointSize), std::ptrdiff_t(0));
    QCOMPARE(offsetOf(inputs, inputs.textScale), std::ptrdiff_t(8));
    QCOMPARE(offsetOf(inputs, inputs.reducedMotion), std::ptrdiff_t(16));
    QCOMPARE(offsetOf(inputs, inputs.reducedTransparency), std::ptrdiff_t(17));
    QCOMPARE(offsetOf(inputs, inputs.highContrast), std::ptrdiff_t(18));

    const ThemeSpec spec;
    QCOMPARE(sizeof(ThemeSpec), std::size_t(608));
    QCOMPARE(offsetOf(spec, spec.schemaVersion), std::ptrdiff_t(0));
    QCOMPARE(offsetOf(spec, spec.id), std::ptrdiff_t(8));
    QCOMPARE(offsetOf(spec, spec.name), std::ptrdiff_t(32));
    QCOMPARE(offsetOf(spec, spec.variant), std::ptrdiff_t(56));
    QCOMPARE(offsetOf(spec, spec.fontFamily), std::ptrdiff_t(80));
    QCOMPARE(offsetOf(spec, spec.monoFontFamily), std::ptrdiff_t(104));
    QCOMPARE(offsetOf(spec, spec.iconTheme), std::ptrdiff_t(128));
    QCOMPARE(offsetOf(spec, spec.colors), std::ptrdiff_t(152));
    QCOMPARE(offsetOf(spec, spec.cornerRadius), std::ptrdiff_t(160));
    QCOMPARE(offsetOf(spec, spec.cornerStyle), std::ptrdiff_t(168));
    QCOMPARE(offsetOf(spec, spec.motionDuration), std::ptrdiff_t(192));
    QCOMPARE(offsetOf(spec, spec.blurEnabled), std::ptrdiff_t(196));
    QCOMPARE(offsetOf(spec, spec.decoration), std::ptrdiff_t(200));
    QCOMPARE(offsetOf(spec, spec.surfaces), std::ptrdiff_t(488));
    QCOMPARE(offsetOf(spec, spec.radii), std::ptrdiff_t(496));
    QCOMPARE(offsetOf(spec, spec.motions), std::ptrdiff_t(504));
    QCOMPARE(offsetOf(spec, spec.accentMode), std::ptrdiff_t(512));
    QCOMPARE(offsetOf(spec, spec.decorationTheme), std::ptrdiff_t(536));
    QCOMPARE(offsetOf(spec, spec.lightVariant), std::ptrdiff_t(560));
    QCOMPARE(offsetOf(spec, spec.darkVariant), std::ptrdiff_t(584));
}

QTEST_MAIN(DensityTests)
#include "tst_density.moc"

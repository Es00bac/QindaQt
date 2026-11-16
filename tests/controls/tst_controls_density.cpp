// SPDX-License-Identifier: GPL-3.0-or-later
// Interface density (ADR-0456): control implicit heights follow Tokens.size.
// At standard density and the default 10 pt body they must equal the literals
// the controls shipped with, so nothing moves for an unchanged desktop.
#include "control_test_support.h"

#include "qindaqt/design_tokens/token_facade.h"

#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QtTest>

using namespace QindaQt::Controls::TestSupport;

class ControlsDensityTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase() { pinDeterministicFonts(); }
    void standardKeepsTheShippedHeights();
    void compactAndSpaciousScaleHeights();
    void largerTextGrowsControlsAndReturns();

private:
    std::unique_ptr<QQuickView> loadProbe();
    static qreal height(QQuickItem *root, const char *name)
    {
        QQuickItem *control = item(root, name);
        return control != nullptr ? control->implicitHeight() : -1.0;
    }
};

std::unique_ptr<QQuickView> ControlsDensityTests::loadProbe()
{
    auto view = std::make_unique<QQuickView>();
    view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
    QString error;
    if (!publishTheme(*view->engine(), QStringLiteral("qinda-dark.json"), {}, &error)) {
        qWarning("%s", qPrintable(error));
        return nullptr;
    }
    view->setSource(QUrl::fromLocalFile(
        QStringLiteral(QINDAQT_CONTROLS_TEST_QML_DIR "/ControlsDensityProbe.qml")));
    if (!view->errors().isEmpty()) {
        qWarning("%s", qPrintable(view->errors().constFirst().toString()));
        return nullptr;
    }
    return view;
}

void ControlsDensityTests::standardKeepsTheShippedHeights()
{
    auto view = loadProbe();
    QVERIFY(view);
    auto *root = view->rootObject();
    QTRY_COMPARE(height(root, "densityButton"), 40.0);
    QTRY_COMPARE(height(root, "densityComboBox"), 40.0);
    QTRY_COMPARE(height(root, "densityTextField"), 40.0);
    QTRY_COMPARE(height(root, "densityTabButton"), 40.0);
    QTRY_COMPARE(height(root, "densitySwitch"), 36.0);
    QTRY_COMPARE(height(root, "densityCheckBox"), 32.0);
    QTRY_COMPARE(height(root, "densitySlider"), 36.0);
    QTRY_COMPARE(height(root, "densitySwatch"), 32.0);
}

void ControlsDensityTests::compactAndSpaciousScaleHeights()
{
    auto view = loadProbe();
    QVERIFY(view);
    auto *root = view->rootObject();
    auto *facade = view->engine()->singletonInstance<QindaQt::DesignTokens::TokenFacade *>(
        QStringLiteral("QindaQt.Tokens"), QStringLiteral("Tokens"));
    QVERIFY(facade != nullptr);
    facade->setDensity(QStringLiteral("compact"));
    // 40 x 0.85 = 34; 32 x 0.85 = 27.2 -> 27 whole pixels.
    QTRY_COMPARE(height(root, "densityButton"), 34.0);
    QTRY_COMPARE(height(root, "densityComboBox"), 34.0);
    QTRY_COMPARE(height(root, "densityTextField"), 34.0);
    QTRY_COMPARE(height(root, "densityTabButton"), 34.0);
    QTRY_COMPARE(height(root, "densityCheckBox"), 27.0);
    // The swatch is content-bound (label text + chip), so only the floor moves.
    QTRY_VERIFY(height(root, "densitySwatch") < 32.0);
    facade->setDensity(QStringLiteral("spacious"));
    // 40 x 1.3 = 52; 32 x 1.3 = 41.6 -> 42.
    QTRY_COMPARE(height(root, "densityButton"), 52.0);
    QTRY_COMPARE(height(root, "densityTextField"), 52.0);
    QTRY_COMPARE(height(root, "densityCheckBox"), 42.0);
    facade->setDensity(QStringLiteral("standard"));
    QTRY_COMPARE(height(root, "densityButton"), 40.0);
}

void ControlsDensityTests::largerTextGrowsControlsAndReturns()
{
    auto view = loadProbe();
    QVERIFY(view);
    auto *root = view->rootObject();
    auto *facade = view->engine()->singletonInstance<QindaQt::DesignTokens::TokenFacade *>(
        QStringLiteral("QindaQt.Tokens"), QStringLiteral("Tokens"));
    QVERIFY(facade != nullptr);
    QindaQt::DesignTokens::AccessibilityInputs inputs;
    inputs.basePointSize = 20.0;
    QString error;
    QVERIFY2(publishTheme(*view->engine(), QStringLiteral("qinda-dark.json"), inputs, &error),
             qPrintable(error));
    // max(1, 20/10) = 2: controls double with the text so they never clip it.
    QTRY_COMPARE(height(root, "densityButton"), 80.0);
    QCOMPARE(facade->size().value(QStringLiteral("control")).toDouble(), 80.0);
}

QTEST_MAIN(ControlsDensityTests)
#include "tst_controls_density.moc"

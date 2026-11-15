// SPDX-License-Identifier: GPL-3.0-or-later
// The cut-corner vocabulary of QindaQt.Controls (ADR-0455): ChamferPlate,
// StitchSeam and LabelTape paint the shapes their names promise, in the
// colors the caller passes, and nothing outside them.
#include "control_test_support.h"

#include <QDir>
#include <QImage>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QtTest>

using namespace QindaQt::Controls::TestSupport;

class ControlsPlatesTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void platesCutTheirChosenCornersOnly_data();
    void platesCutTheirChosenCornersOnly();
    void activePlateCarriesStripeAndInsetLine();
    void seamAndTapePaintInsideTheirBounds();

private:
    QImage render(const QString &theme);
    QColor token(const char *group, const char *role) const;

    std::unique_ptr<QQuickView> m_view;
};

namespace {

constexpr int ProbeWidth = 480;
constexpr int ProbeHeight = 200;

// AGENT-GUARD: derive the scale from the captured size. A grabbed software
// frame reports devicePixelRatio 1 even under QT_SCALE_FACTOR=2, so trusting
// that property samples the wrong pixel on every scaled run.
qreal scaleOf(const QImage &image)
{
    return qreal(image.width()) / ProbeWidth;
}

// Sample in logical pixels whatever the scale factor of the run.
QColor at(const QImage &image, qreal x, qreal y)
{
    const qreal ratio = scaleOf(image);
    return image.pixelColor(qRound(x * ratio), qRound(y * ratio));
}

bool near(const QColor &actual, const QColor &expected, int tolerance = 3)
{
    return qAbs(actual.red() - expected.red()) <= tolerance
        && qAbs(actual.green() - expected.green()) <= tolerance
        && qAbs(actual.blue() - expected.blue()) <= tolerance;
}

}

void ControlsPlatesTests::initTestCase()
{
    pinDeterministicFonts();
}

QImage ControlsPlatesTests::render(const QString &theme)
{
    m_view = std::make_unique<QQuickView>();
    m_view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
    QString error;
    if (!publishTheme(*m_view->engine(), theme, {}, &error)) {
        qWarning("%s", qPrintable(error));
        return {};
    }
    m_view->setSource(QUrl::fromLocalFile(
        QStringLiteral(QINDAQT_CONTROLS_TEST_QML_DIR "/ControlsPlatesProbe.qml")));
    if (!m_view->errors().isEmpty()) {
        qWarning("%s", qPrintable(m_view->errors().constFirst().toString()));
        return {};
    }
    m_view->resize(ProbeWidth, ProbeHeight);
    m_view->show();
    if (!QTest::qWaitForWindowExposed(m_view.get())) {
        return {};
    }
    QImage image = m_view->grabWindow();
    // AGENT-NOTE: review pictures are written only on request, so an ordinary
    // test run leaves nothing behind (ADR-0455 review loop).
    const QString reviewDir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (!reviewDir.isEmpty() && QDir().mkpath(reviewDir)) {
        QString name = theme;
        name.chop(5);
        image.save(QDir(reviewDir).filePath(
            QStringLiteral("controls-plates-%1-%2x.png").arg(name).arg(scaleOf(image))));
    }
    return image;
}

QColor ControlsPlatesTests::token(const char *group, const char *role) const
{
    QObject *tokens = m_view->engine()->singletonInstance<QObject *>("QindaQt.Tokens", "Tokens");
    return tokens->property(group).toMap().value(QString::fromLatin1(role)).value<QColor>();
}

void ControlsPlatesTests::platesCutTheirChosenCornersOnly_data()
{
    QTest::addColumn<QString>("theme");
    QTest::newRow("dark") << QStringLiteral("qinda-dark.json");
    QTest::newRow("light") << QStringLiteral("qinda-light.json");
}

void ControlsPlatesTests::platesCutTheirChosenCornersOnly()
{
    QFETCH(QString, theme);
    const QImage image = render(theme);
    QVERIFY(!image.isNull());
    const QColor ground = token("bg", "base");
    const QColor raised = token("bg", "raised");
    const QColor highest = token("bg", "highest");

    // restingPlate (20,20 120x60, cut 12, issued corners: top-left and bottom-right).
    QVERIFY(near(at(image, 22, 22), ground));    // inside the top-left cut
    QVERIFY(near(at(image, 137, 77), ground));   // inside the bottom-right cut
    QVERIFY(near(at(image, 137, 22), raised));   // top-right stays square
    QVERIFY(near(at(image, 22, 77), raised));    // bottom-left stays square
    QVERIFY(near(at(image, 80, 50), raised));    // body
    QVERIFY(near(at(image, 34, 28), raised));    // just inside the cut's diagonal
    QVERIFY(near(at(image, 16, 50), ground));    // nothing painted outside

    // tabPlate (300,20 160x60): only the top-left corner is cut.
    QVERIFY(near(at(image, 302, 22), ground));
    QVERIFY(near(at(image, 456, 76), highest));
    QVERIFY(near(at(image, 456, 23), highest));
}

void ControlsPlatesTests::activePlateCarriesStripeAndInsetLine()
{
    const QImage image = render(QStringLiteral("qinda-dark.json"));
    QVERIFY(!image.isNull());
    const QColor accent = token("accent", "default");
    const QColor highest = token("bg", "highest");
    const QColor ground = token("bg", "base");

    // activePlate (160,20 120x60, stripe 4 on the left edge, cut 12).
    QVERIFY(near(at(image, 162, 50), accent, 24)); // the stripe (edge pixels blend at fractional scales)
    QVERIFY(near(at(image, 162, 77), accent, 24)); // runs to the square bottom-left corner
    QVERIFY(near(at(image, 161, 22), ground));   // and is clipped by the top-left cut
    QVERIFY(near(at(image, 220, 50), highest));  // body
    // The inset line is a faint lift of the fill, never the full foreground.
    const QColor line = at(image, 220, 23.2);
    QVERIFY(line.lightness() > highest.lightness());
    QVERIFY(line.lightness() < token("fg", "default").lightness());
}

void ControlsPlatesTests::seamAndTapePaintInsideTheirBounds()
{
    const QImage image = render(QStringLiteral("qinda-dark.json"));
    QVERIFY(!image.isNull());
    const QColor ground = token("bg", "base");
    const QColor ink = token("fg", "default");

    // horizontalSeam (20,100 200x9): rule on its middle row, stitches cross it.
    QVERIFY(!near(at(image, 120, 104), ground));     // the rule
    QVERIFY(near(at(image, 120, 101), ground));      // above the rule, past the stitches
    QVERIFY(near(at(image, 24, 101), ink, 8));       // first stitch, full strength
    QVERIFY(near(at(image, 28, 107), ink, 8));       // second stitch
    QVERIFY(near(at(image, 120, 112), ground));      // nothing below the item

    // tape (20,130 160x24, notch 4): ends are notched at mid height.
    QVERIFY(near(at(image, 21, 142), ground));       // inside the left notch
    QVERIFY(near(at(image, 178.5, 142), ground));    // inside the right notch
    QVERIFY(near(at(image, 22.5, 132.5), ink, 24)); // the corner is tape
    QVERIFY(near(at(image, 40, 150), ink, 8));       // body
}

QTEST_MAIN(ControlsPlatesTests)
#include "tst_controls_plates.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
// Urushi lacquer inlay primitives of QindaQt.Controls (ADR-0465): InlayPlate
// and InlayDivider paint translucent lacquer surfaces, active metallic inlay
// rails, and tapered brass hairlines cleanly on dark and light themes.
#include "control_test_support.h"

#include <QDir>
#include <QImage>
#include <QQmlEngine>
#include <QQuickView>
#include <QtTest>

using namespace QindaQt::Controls::TestSupport;

namespace {

constexpr int ProbeWidth = 480;
constexpr int ProbeHeight = 200;

qreal scaleOf(const QImage &image)
{
    return qreal(image.width()) / ProbeWidth;
}

QColor at(const QImage &image, qreal x, qreal y)
{
    const qreal ratio = scaleOf(image);
    return image.pixelColor(qRound(x * ratio), qRound(y * ratio));
}

bool near(const QColor &a, const QColor &b, int tolerance = 14)
{
    return qAbs(a.red() - b.red()) <= tolerance
        && qAbs(a.green() - b.green()) <= tolerance
        && qAbs(a.blue() - b.blue()) <= tolerance;
}

} // namespace

class ControlsInlayTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void platesAndDividersPaintOnBothUrushiThemes_data();
    void platesAndDividersPaintOnBothUrushiThemes();
    void reviewClockCalendarPopup();
    void reviewPressPrimitives();

private:
    QImage render(const QString &theme);
    QColor token(const char *group, const char *role) const;

    std::unique_ptr<QQuickView> m_view;
};

void ControlsInlayTests::initTestCase()
{
    pinDeterministicFonts();
}

QImage ControlsInlayTests::render(const QString &theme)
{
    m_view = std::make_unique<QQuickView>();
    m_view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
    QString error;
    if (!publishTheme(*m_view->engine(), theme, {}, &error)) {
        qWarning("%s", qPrintable(error));
        return {};
    }
    m_view->setSource(QUrl::fromLocalFile(
        QStringLiteral(QINDAQT_CONTROLS_TEST_QML_DIR "/ControlsInlayProbe.qml")));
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
    const QString reviewDir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (!reviewDir.isEmpty() && QDir().mkpath(reviewDir)) {
        QString name = theme;
        name.chop(5);
        image.save(QDir(reviewDir).filePath(
            QStringLiteral("controls-inlay-%1-%2x.png").arg(name).arg(scaleOf(image))));
    }
    return image;
}

QColor ControlsInlayTests::token(const char *group, const char *role) const
{
    QObject *tokens = m_view->engine()->singletonInstance<QObject *>("QindaQt.Tokens", "Tokens");
    return tokens->property(group).toMap().value(QString::fromLatin1(role)).value<QColor>();
}

void ControlsInlayTests::platesAndDividersPaintOnBothUrushiThemes_data()
{
    QTest::addColumn<QString>("theme");
    QTest::newRow("urushi-dark") << QStringLiteral("qinda-urushi.json");
    QTest::newRow("urushi-washi-light") << QStringLiteral("qinda-urushi-washi.json");
}

void ControlsInlayTests::platesAndDividersPaintOnBothUrushiThemes()
{
    QFETCH(QString, theme);
    const QImage image = render(theme);
    QVERIFY(!image.isNull());
    const QColor ground = token("bg", "base");
    const QColor raised = token("bg", "raised");
    const QColor highest = token("bg", "highest");
    const QColor accent = token("accent", "default");

    // Resting plate fills its center with raised and leaves corners rounded.
    QVERIFY(near(at(image, 85, 50), raised));
    QVERIFY(near(at(image, 21, 21), ground));

    // Active left-rail plate carries the metallic gold inlay bar on its left.
    QVERIFY(near(at(image, 235, 50), highest));
    QVERIFY(near(at(image, 171, 50), accent, 32));
    QVERIFY(!near(at(image, 171, 50), highest, 10));

    // Active bottom-rail plate carries the metallic gold inlay bar on its bottom.
    QVERIFY(near(at(image, 390, 78), accent, 32));

    // Horizontal and vertical dividers paint inside their midpoints and leave
    // background untouched outside.
    QVERIFY(!near(at(image, 120, 123), ground, 4));
    QVERIFY(near(at(image, 120, 110), ground, 4));
    QVERIFY(!near(at(image, 263, 140), ground, 4));
    QVERIFY(near(at(image, 250, 140), ground, 4));
}


void ControlsInlayTests::reviewClockCalendarPopup()
{
    const QString reviewDir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (reviewDir.isEmpty()) {
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    }
    QDir().mkpath(reviewDir);
    for (const QString &theme : {QStringLiteral("qinda-urushi.json"),
                                 QStringLiteral("qinda-urushi-washi.json"),
                                 QStringLiteral("qinda-kinetica-night.json"),
                                 QStringLiteral("qinda-kinetica-press.json")}) {
        auto view = std::make_unique<QQuickView>();
        view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
        QString error;
        QVERIFY2(publishTheme(*view->engine(), theme, {}, &error), qPrintable(error));
        view->setSource(QUrl::fromLocalFile(
            QStringLiteral(QINDAQT_CONTROLS_TEST_QML_DIR "/ClockCalendarReviewProbe.qml")));
        QVERIFY2(view->errors().isEmpty(),
                 qPrintable(view->errors().isEmpty() ? QString() : view->errors().constFirst().toString()));
        view->resize(460, 620);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        QTest::qWait(150);
        QImage image = view->grabWindow();
        QString tag = theme;
        tag.chop(5);
        QVERIFY(image.save(QDir(reviewDir).filePath(
            QStringLiteral("clock-calendar-popup-%1.png").arg(tag))));
    }
}


void ControlsInlayTests::reviewPressPrimitives()
{
    const QString reviewDir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    for (const QString &theme : {QStringLiteral("qinda-kinetica-night.json"),
                                 QStringLiteral("qinda-kinetica-press.json")}) {
        auto view = std::make_unique<QQuickView>();
        view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
        QString error;
        QVERIFY2(publishTheme(*view->engine(), theme, {}, &error), qPrintable(error));
        view->setSource(QUrl::fromLocalFile(
            QStringLiteral(QINDAQT_CONTROLS_TEST_QML_DIR "/ControlsPressProbe.qml")));
        QVERIFY2(view->errors().isEmpty(),
                 qPrintable(view->errors().isEmpty() ? QString() : view->errors().constFirst().toString()));
        view->resize(640, 220);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        QTest::qWait(80);
        const QImage image = view->grabWindow();
        QVERIFY(!image.isNull());
        QCOMPARE(image.size(), QSize(640, 220));
        if (!reviewDir.isEmpty()) {
            QDir().mkpath(reviewDir);
            QString tag = theme;
            tag.chop(5);
            QVERIFY(image.save(QDir(reviewDir).filePath(
                QStringLiteral("controls-press-%1-1x.png").arg(tag))));
        }
    }
}

QTEST_MAIN(ControlsInlayTests)
#include "tst_controls_inlay.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/decoration_painter/decoration_button_style.h"
#include "qindaqt/decoration_painter/decoration_painter.h"

#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QTest>

#include <cmath>

// ADR-0457: window chrome typography and the handlebar button style. The
// chrome map carries the QindaQt interface font; the title bar grows to hold
// it, and a contained window's handlebar follows the effective button style.
using namespace QindaQt::Decoration;

namespace {

DecorationChrome chromeWith(const QString &style, double pointSize = 0.0)
{
    DecorationChrome chrome;
    chrome.surface = QColor(QStringLiteral("#20242a"));
    chrome.surfaceRaised = QColor(QStringLiteral("#2c313a"));
    chrome.border = QColor(QStringLiteral("#4a5261"));
    chrome.text = QColor(QStringLiteral("#f2f4f7"));
    chrome.textMuted = QColor(QStringLiteral("#a4adba"));
    chrome.close = QColor(QStringLiteral("#ff5f57"));
    chrome.minimize = QColor(QStringLiteral("#febc2e"));
    chrome.maximize = QColor(QStringLiteral("#28c840"));
    chrome.buttonStyle = style;
    chrome.fontPointSize = pointSize;
    return chrome;
}

// How many pixels of the image sit near `color`.
int pixelsNear(const QImage &image, const QColor &color, int tolerance = 24)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (pixel.alpha() > 200 && std::abs(pixel.red() - color.red()) <= tolerance
                && std::abs(pixel.green() - color.green()) <= tolerance
                && std::abs(pixel.blue() - color.blue()) <= tolerance) {
                ++count;
            }
        }
    }
    return count;
}

QImage paintHandle(const DecorationChrome &chrome)
{
    QImage image(160, 14, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    DecorationFrameVisual frame;
    frame.size = QSizeF(160.0, 80.0);
    frame.memberHandle = true;
    QPainter painter(&image);
    paintMemberHandle(painter, chrome, frame);
    for (const auto &button : layoutMemberHandle(chrome, frame.size).buttons) {
        paintDecorationButton(painter, chrome, frame, button);
    }
    painter.end();
    return image;
}

} // namespace

class ChromeTypographyTests final : public QObject {
    Q_OBJECT
private slots:
    void fontKeysRoundTripAndDefaultsAreOmitted();
    void malformedFontKeysFallBack();
    void captionFontFollowsThePublishedFontAndKeepsTheWeight();
    void titleHeightAtTenPointsEqualsTheAuthoredHeight();
    void titleHeightGrowsToHoldALargerFont();
    void authoredHeightStillWinsWhenLarger();
    void absentFontKeepsTodaysHeightAndFallbackFont();
    void handlebarKeycapsPaintKeysNotDots();
    void handlebarKeepsDotsForTheTrafficLightFamily();
    void handlebarFollowsEveryNonDotStyle();
};

void ChromeTypographyTests::fontKeysRoundTripAndDefaultsAreOmitted()
{
    auto chrome = chromeWith(QStringLiteral("keycaps"), 14.5);
    chrome.fontFamily = QStringLiteral("Noto Sans");
    const auto map = chrome.toVariantMap();
    QCOMPARE(map.value(QStringLiteral("fontPointSize")).toDouble(), 14.5);
    QCOMPARE(map.value(QStringLiteral("fontFamily")).toString(), QStringLiteral("Noto Sans"));
    const auto decoded = DecorationChrome::fromVariantMap(map);
    QCOMPARE(decoded.fontPointSize, 14.5);
    QCOMPARE(decoded.fontFamily, QStringLiteral("Noto Sans"));
    // A chrome with no confirmed font publishes neither key (byte-identical).
    const auto plain = chromeWith(QStringLiteral("symbols")).toVariantMap();
    QVERIFY(!plain.contains(QStringLiteral("fontPointSize")));
    QVERIFY(!plain.contains(QStringLiteral("fontFamily")));
}

void ChromeTypographyTests::malformedFontKeysFallBack()
{
    for (const QVariant &bad : {QVariant(QStringLiteral("big")), QVariant(-3.0), QVariant(0.5),
                                QVariant(5000.0), QVariant(true)}) {
        const auto decoded = DecorationChrome::fromVariantMap(
            {{QStringLiteral("fontPointSize"), bad},
             {QStringLiteral("fontFamily"), 7}});
        QCOMPARE(decoded.fontPointSize, 0.0);
        QVERIFY(decoded.fontFamily.isEmpty());
    }
}

void ChromeTypographyTests::captionFontFollowsThePublishedFontAndKeepsTheWeight()
{
    QFont fallback;
    fallback.setPointSizeF(9.0);
    auto chrome = chromeWith(QStringLiteral("symbols"), 15.0);
    chrome.fontFamily = QStringLiteral("Monospace");
    auto font = decorationCaptionFont(chrome, fallback);
    QCOMPARE(font.pointSizeF(), 15.0);
    QCOMPARE(font.family(), QStringLiteral("Monospace"));
    QCOMPARE(font.weight(), QFont::DemiBold);
    // The theme's caption weight option still applies.
    chrome.titleWeight = QFont::Bold;
    QCOMPARE(decorationCaptionFont(chrome, fallback).weight(), QFont::Bold);
    // The size follows the published value across a change (text scale).
    chrome.fontPointSize = 21.0;
    QCOMPARE(decorationCaptionFont(chrome, fallback).pointSizeF(), 21.0);
}

void ChromeTypographyTests::titleHeightAtTenPointsEqualsTheAuthoredHeight()
{
    for (const QString &style : {QStringLiteral("symbols"), QStringLiteral("keycaps"),
                                 QStringLiteral("flat"), QStringLiteral("chunky")}) {
        const auto withFont = chromeWith(style, 10.0);
        QCOMPARE(decorationTitleHeight(withFont), decorationAuthoredTitleHeight(withFont));
        QCOMPARE(decorationTitleHeight(withFont), decorationTitleHeight(chromeWith(style)));
    }
    QCOMPARE(decorationTitleHeight(chromeWith(QStringLiteral("symbols"), 10.0)),
             DecorationTitleHeight);
}

void ChromeTypographyTests::titleHeightGrowsToHoldALargerFont()
{
    const auto chrome = chromeWith(QStringLiteral("symbols"), 16.0);
    const QFontMetricsF metrics(decorationCaptionFont(chrome, QFont()));
    const qreal height = decorationTitleHeight(chrome);
    QVERIFY2(height > DecorationTitleHeight, qPrintable(QString::number(height)));
    QVERIFY(height >= metrics.height() + DecorationTitleFontPadding);
    QCOMPARE(height, std::ceil(metrics.height() + DecorationTitleFontPadding));
    // Borders, caption rect and button centering follow the one value.
    QCOMPARE(decorationBorders(chrome, false).top(), height);
    const auto buttons = layoutDecorationButtons(chrome, QSizeF(300.0, 200.0));
    QVERIFY(!buttons.isEmpty());
    QCOMPARE(decorationCaptionRect(chrome, QSizeF(300.0, 200.0), buttons).height(), height);
    QVERIFY(decorationTitleHeight(chromeWith(QStringLiteral("symbols"), 24.0)) > height);
}

void ChromeTypographyTests::authoredHeightStillWinsWhenLarger()
{
    auto chrome = chromeWith(QStringLiteral("symbols"), 10.0);
    chrome.titleHeight = 40.0;
    QCOMPARE(decorationTitleHeight(chrome), 40.0);
}

void ChromeTypographyTests::absentFontKeepsTodaysHeightAndFallbackFont()
{
    const auto chrome = chromeWith(QStringLiteral("symbols"));
    QCOMPARE(decorationTitleHeight(chrome), DecorationTitleHeight);
    QFont fallback;
    fallback.setPointSizeF(13.0);
    fallback.setFamily(QStringLiteral("Serif"));
    const auto font = decorationCaptionFont(chrome, fallback);
    QCOMPARE(font.pointSizeF(), 13.0);
    QCOMPARE(font.family(), QStringLiteral("Serif"));
}

void ChromeTypographyTests::handlebarKeycapsPaintKeysNotDots()
{
    const QColor bone(0xF3, 0xEB, 0xDD);
    const auto keycaps = paintHandle(chromeWith(QStringLiteral("keycaps")));
    // Three bone keys are on the bar and no stoplight red/yellow/green dot.
    QVERIFY2(pixelsNear(keycaps, bone) > 40, "keycaps handlebar paints no bone keys");
    for (const QColor &dot : {QColor(QStringLiteral("#ff5f57")), QColor(QStringLiteral("#febc2e")),
                              QColor(QStringLiteral("#28c840"))}) {
        QCOMPARE(pixelsNear(keycaps, dot, 12), 0);
    }
    // The same bar under the traffic-light style does paint the dots.
    const auto lights = paintHandle(chromeWith(QStringLiteral("symbols")));
    QVERIFY(pixelsNear(lights, QColor(QStringLiteral("#ff5f57")), 12) > 10);
    QVERIFY(pixelsNear(lights, bone) * 4 < pixelsNear(keycaps, bone));
}

void ChromeTypographyTests::handlebarKeepsDotsForTheTrafficLightFamily()
{
    for (const QString &style : {QStringLiteral("traffic-lights"), QStringLiteral("symbols"),
                                 QStringLiteral("dots")}) {
        const auto image = paintHandle(chromeWith(style));
        QVERIFY2(pixelsNear(image, QColor(QStringLiteral("#ff5f57")), 12) > 10,
                 qPrintable(style));
    }
}

void ChromeTypographyTests::handlebarFollowsEveryNonDotStyle()
{
    // Every other named style paints through the shared style painter, so its
    // handlebar differs from the traffic-light bar instead of copying it.
    const auto lights = paintHandle(chromeWith(QStringLiteral("symbols")));
    for (const auto &style : decorationButtonStyles()) {
        const bool dots = (style.shape == DecorationButtonShape::Circle
                           || style.shape == DecorationButtonShape::Dot)
            && style.fill == DecorationButtonFill::Solid;
        if (dots) {
            continue;
        }
        const auto image = paintHandle(chromeWith(style.name));
        QVERIFY2(image != lights, qPrintable(style.name));
    }
}

QTEST_MAIN(ChromeTypographyTests)
#include "tst_chrome_typography.moc"

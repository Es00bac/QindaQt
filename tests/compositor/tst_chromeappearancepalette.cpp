// SPDX-License-Identifier: GPL-3.0-or-later
#include "chromeappearancepalette.h"

#include "qindaqt/themes/theme_loader.h"

#include <QtTest>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace QindaQt::Compositor::KWinIntegration;

namespace {
double luminance(const QColor &color) {
  const auto linear = [](double channel) {
    channel /= 255.0;
    return channel <= 0.04045 ? channel / 12.92
                              : std::pow((channel + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * linear(color.red()) + 0.7152 * linear(color.green()) +
         0.0722 * linear(color.blue());
}

double contrast(const QColor &left, const QColor &right) {
  const auto light = std::max(luminance(left), luminance(right));
  const auto dark = std::min(luminance(left), luminance(right));
  return (light + 0.05) / (dark + 0.05);
}
} // namespace

class ChromeAppearancePaletteTest final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void mapsThemeColors_data();
  void mapsThemeColors();
  void typefaceFollowsFamilySizeAndTextScale();
  void absentOrRejectedSnapshotKeepsTheFallback();
  void typefaceReachesTheDecorationMapAndRoundTrips();
};

// ADR-0457: the chrome typeface is fonts.pointSize x accessibility.textScale
// in fonts.family, and exists only once a snapshot confirmed it.
void ChromeAppearancePaletteTest::typefaceFollowsFamilySizeAndTextScale() {
  auto face = chromeTypefaceFor(true, QStringLiteral(" Noto Sans "), 10.0, 1.0);
  QVERIFY(face.isSet());
  QCOMPARE(face.family, QStringLiteral("Noto Sans"));
  QCOMPARE(face.pointSize, 10.0);
  QCOMPARE(chromeTypefaceFor(true, QStringLiteral("Noto Sans"), 12.0, 1.0).pointSize, 12.0);
  QCOMPARE(chromeTypefaceFor(true, QStringLiteral("Noto Sans"), 12.0, 1.5).pointSize, 18.0);
  // Out-of-range inputs clamp exactly as AccessibilityInputs::normalized().
  QCOMPARE(chromeTypefaceFor(true, {}, 2.0, 1.0).pointSize, 6.0);
  QCOMPARE(chromeTypefaceFor(true, {}, 10.0, 9.0).pointSize, 30.0);
  QCOMPARE(face.font().pointSizeF(), 10.0);
  QCOMPARE(face.font().family(), QStringLiteral("Noto Sans"));
}

void ChromeAppearancePaletteTest::absentOrRejectedSnapshotKeepsTheFallback() {
  QVERIFY(!chromeTypefaceFor(false, QStringLiteral("Noto Sans"), 16.0, 2.0).isSet());
  QVERIFY(!chromeTypefaceFor(true, QStringLiteral("Noto Sans"),
                             std::numeric_limits<double>::quiet_NaN(), 1.0).isSet());
  // An unset typeface leaves the map byte-identical and the font the app's.
  const QVariantMap map{{QStringLiteral("text"), QColor(Qt::black)}};
  QCOMPARE(withChromeTypeface(map, {}), map);
  QCOMPARE(chromeTypefaceFor(false, {}, 16.0, 2.0).font(), QFont());
}

void ChromeAppearancePaletteTest::typefaceReachesTheDecorationMapAndRoundTrips() {
  const auto face = chromeTypefaceFor(true, QStringLiteral("Noto Sans"), 12.0, 1.25);
  const auto map = withChromeTypeface({}, face);
  const auto chrome = QindaQt::Decoration::DecorationChrome::fromVariantMap(map);
  QCOMPARE(chrome.fontPointSize, 15.0);
  QCOMPARE(chrome.fontFamily, QStringLiteral("Noto Sans"));
  QCOMPARE(QindaQt::Decoration::decorationCaptionFont(chrome, QFont()).pointSizeF(), 15.0);
}

void ChromeAppearancePaletteTest::mapsThemeColors_data() {
  QTest::addColumn<QString>("themeId");
  QTest::newRow("light") << QStringLiteral("qinda-light");
  QTest::newRow("dark") << QStringLiteral("qinda-dark");
  QTest::newRow("high-contrast") << QStringLiteral("qinda-high-contrast");
}

void ChromeAppearancePaletteTest::mapsThemeColors() {
  QFETCH(QString, themeId);
  const auto loaded = QindaQt::Themes::ThemeLoader::fromFile(
      QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/") + themeId +
      QStringLiteral(".json"));
  QVERIFY2(loaded.ok, qPrintable(loaded.error));
  const auto palette = chromePaletteForTheme(loaded.theme);
  QString error;
  QVERIFY2(palette.isValid(&error), qPrintable(error));
  QCOMPARE(palette.surface,
           loaded.theme.colors.value(QStringLiteral("surface")));
  QCOMPARE(palette.text, loaded.theme.colors.value(QStringLiteral("text")));
  QVERIFY(contrast(palette.text, palette.surfaceRaised) >= 4.5);
  QVERIFY(contrast(palette.textMuted, palette.surface) >= 4.5);
  QCOMPARE(decorationPaletteProperties(palette, loaded.theme)
               .value(QStringLiteral("text"))
               .value<QColor>(),
           palette.text);
  const auto native = nativePaletteForTheme(loaded.theme);
  QCOMPARE(native.color(QPalette::Window),
           loaded.theme.colors.value(QStringLiteral("surface")));
  QCOMPARE(native.color(QPalette::Base),
           loaded.theme.colors.value(QStringLiteral("surfaceRaised")));
  QCOMPARE(native.color(QPalette::Text),
           loaded.theme.colors.value(QStringLiteral("text")));
  QCOMPARE(native.color(QPalette::Highlight),
           loaded.theme.colors.value(QStringLiteral("accent")));
  QCOMPARE(native.color(QPalette::HighlightedText),
           loaded.theme.colors.value(QStringLiteral("accentText")));
  QVERIFY(contrast(native.color(QPalette::Text),
                   native.color(QPalette::Base)) >= 4.5);
  QVERIFY(contrast(native.color(QPalette::HighlightedText),
                   native.color(QPalette::Highlight)) >= 4.5);
}

QTEST_MAIN(ChromeAppearancePaletteTest)
#include "tst_chromeappearancepalette.moc"

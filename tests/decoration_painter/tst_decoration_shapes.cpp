// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/decoration_painter/decoration_painter.h>
#include <qindaqt/decoration_painter/decoration_button_style.h>
#include <qindaqt/themes/theme_loader.h>
#include <QDir>
#include <QImage>
#include <QPainter>
#include <QtTest>
using namespace QindaQt::Decoration;
class DecorationShapeTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void everyThemeAndButtonStyleSupportsBothShapes() {
    QStringList roots{QStringLiteral(QINDAQT_SOURCE_DIR) + "/data/themes"};
    const auto extra = qEnvironmentVariable("QINDAQT_TEST_EXTRA_THEMES"); if (!extra.isEmpty()) roots.append(extra);
    int checked = 0;
    for (const auto &root : roots) for (const auto &file : QDir(root).entryList({"*.json"}, QDir::Files)) {
      const auto theme = QindaQt::Themes::ThemeLoader::fromFile(QDir(root).filePath(file));
      QVERIFY2(theme.ok, qPrintable(theme.error));
      DecorationFrameVisual frame; frame.size = {520, 190}; frame.caption = "Console";
      frame.font = QFont("sans-serif", 10);
      for (const auto &button : decorationButtonStyles()) {
        ChromePreferences prefs; prefs.windowButtonStyle = button.name;
        prefs.windowButtonSide = "right"; prefs.windowTitleShape = "tab";
        const auto chrome = resolveWindowChrome(theme.theme, prefs);
        QCOMPARE(effectiveButtonSide(chrome), DecorationButtonSide::Left);
        const auto width = decorationTitleTabWidth(chrome, frame);
        QVERIFY(width >= 120 && width < frame.size.width());
        const auto cutout = decorationTransparentTitleRegion(chrome, frame);
        QVERIFY(cutout.contains(QPoint(500, 5))); QVERIFY(!cutout.contains(QPoint(10, 5)));
        for (const auto &control : layoutDecorationButtons(chrome, frame.size))
          QVERIFY2(control.geometry.right() < width, qPrintable(file + " / " + button.name));
        QImage tab(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied); tab.fill(Qt::transparent);
        { QPainter painter(&tab); paintDecorationTitle(painter, chrome, frame); }
        QCOMPARE(tab.pixelColor(500, 5).alpha(), 0);
        QCOMPARE(DecorationChrome::fromVariantMap(chrome.toVariantMap()).titleShape, QStringLiteral("tab"));
        prefs.windowTitleShape = "full-width";
        const auto full = resolveWindowChrome(theme.theme, prefs);
        QCOMPARE(effectiveButtonSide(full), DecorationButtonSide::Right);
        QCOMPARE(decorationTitleTabWidth(full, frame), frame.size.width());
        QVERIFY(decorationTransparentTitleRegion(full, frame).isEmpty());
        QImage bar(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied); bar.fill(Qt::transparent);
        { QPainter painter(&bar); paintDecorationTitle(painter, full, frame); }
        QVERIFY(bar.pixelColor(500, 5).alpha() > 0);
        ++checked;
      }
      for (const auto &shape : {QStringLiteral("classic"), QStringLiteral("split-deck")}) {
        ChromePreferences prefs; prefs.containerTitleLayout = shape;
        const auto style = resolveContainerStyle(theme.theme, prefs);
        QCOMPARE(style.titleLayout, shape == "classic" ? QindaQt::HybridChrome::ContainerTitleLayout::Classic
                                                      : QindaQt::HybridChrome::ContainerTitleLayout::SplitDeck);
      }
    }
    QVERIFY(checked >= 100);
  }
};
QTEST_MAIN(DecorationShapeTests)
#include "tst_decoration_shapes.moc"

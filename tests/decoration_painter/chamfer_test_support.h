// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Shared fixtures for the Qind Qompany "workshop issue" chrome tests: the two
// shipped themes and the workshop-issue decoration document, resolved exactly
// the way the compositor resolves window chrome.
#include <qindaqt/decoration_painter/decoration_painter.h>
#include <qindaqt/decoration_painter/decoration_shadow.h>
#include <qindaqt/themes/decoration_theme_loader.h>
#include <qindaqt/themes/theme_loader.h>

#include <QDir>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QtTest>

#include <optional>

namespace ChamferTest {

using namespace QindaQt::Decoration;

inline QString sourcePath(const QString &relative)
{
    return QStringLiteral(QINDAQT_SOURCE_DIR) + QLatin1Char('/') + relative;
}

inline QindaQt::Themes::ThemeSpec loadTheme(const QString &id)
{
    const auto result = QindaQt::Themes::ThemeLoader::fromFile(
        sourcePath(QStringLiteral("data/themes/%1.json").arg(id)));
    if (!result.ok) {
        qFatal("theme %s: %s", qPrintable(id), qPrintable(result.error));
    }
    return result.theme;
}

inline QindaQt::Themes::DecorationThemeSpec loadWorkshopIssue()
{
    const auto result = QindaQt::Themes::DecorationThemeLoader::fromFile(
        sourcePath(QStringLiteral("data/decorations/workshop-issue.json")));
    if (!result.ok) {
        qFatal("workshop-issue: %s", qPrintable(result.error));
    }
    return result.theme;
}

// The compositor's layering: theme chrome, then the theme's paired document,
// then default preferences.
inline DecorationChrome windowChrome(const QString &themeId)
{
    const auto theme = loadTheme(themeId);
    return decorateWindowChrome(DecorationChrome::fromTheme(theme), theme, loadWorkshopIssue(),
                                ChromePreferences{});
}

inline DecorationFrameVisual frameVisual(const QSizeF &size, bool active,
                                         const QString &caption = QStringLiteral("Field Notes"))
{
    DecorationFrameVisual frame;
    frame.size = size;
    frame.active = active;
    frame.caption = caption;
    frame.font = QFont(QStringLiteral("sans-serif"), 10);
    return frame;
}

inline QImage paintTitleOnly(const DecorationChrome &chrome, const DecorationFrameVisual &frame,
                             bool withButtons = false)
{
    QImage image(frame.size.toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    if (withButtons) {
        paintDecoration(painter, chrome, frame, layoutDecorationButtons(chrome, frame.size));
    } else {
        paintDecorationTitle(painter, chrome, frame);
    }
    return image;
}

// A window as the live decoration shows it: shadow behind, client area in the
// theme surface, then the chrome. Origin and scale are the caller's.
inline void paintWindow(QPainter &painter, const DecorationChrome &chrome,
                        const DecorationFrameVisual &frame)
{
    painter.save();
    const auto style = decorationVisualStyleFor(chrome, frame.maximized);
    paintDecorationShadow(painter, style, chrome, frame);
    const auto borders = decorationBorders(chrome, frame.maximized);
    painter.fillRect(QRectF(borders.left(), borders.top(),
                            frame.size.width() - borders.left() - borders.right(),
                            frame.size.height() - borders.top() - borders.bottom()),
                     chrome.surface);
    paintDecoration(painter, chrome, frame, layoutDecorationButtons(chrome, frame.size));
    painter.restore();
}

inline QString reviewDir()
{
    return qEnvironmentVariable("QINDAQT_REVIEW_DIR");
}

inline void saveReview(const QImage &image, const QString &name)
{
    const QString dir = reviewDir();
    if (dir.isEmpty()) {
        return;
    }
    QDir().mkpath(dir);
    QVERIFY2(image.save(QDir(dir).filePath(name)), qPrintable(name));
}

} // namespace ChamferTest

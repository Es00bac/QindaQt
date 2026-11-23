// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"
#include "qindaqt/themes/decoration_theme_spec.h"
#include "qindaqt/themes/theme_spec.h"

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QLatin1String>
#include <QList>
#include <QStringList>
#include <QMarginsF>
#include <QRectF>
#include <QRegion>
#include <QSizeF>
#include <QString>
#include <QVariantMap>

#include <optional>

class QPainter;

// AGENT-CONTRACT: The one renderer for QindaQt window chrome (ADR-0127).
// The KDecoration plugin paints live windows through these functions, and
// the Settings Appearance preview paints the same functions into an item, so
// a preview can never drift from what the compositor draws. Nothing here
// touches KDecoration, KWin, or a service client: inputs are a resolved
// DecorationChrome, a frame state, and a painter.
namespace QindaQt::Decoration {

constexpr qreal DecorationTitleHeight = 24.0;
constexpr qreal DecorationCornerRadius = 10.0;
constexpr qreal DecorationClassicButtonSize = 14.0;
constexpr qreal DecorationGlyphButtonSize = 16.0;
constexpr qreal DecorationButtonSpacing = 8.0;
// Contained windows (ADR-0131): container members keep a compact handlebar
// instead of a full title bar, tall enough to grab, with miniature stoplight
// controls in 12 px hit cells and a quieter corner radius.
constexpr qreal DecorationMemberHandleHeight = 14.0;
constexpr qreal DecorationMemberCornerRadius = 6.0;
constexpr qreal DecorationMiniButtonCell = 12.0;
constexpr qreal DecorationMiniButtonSpacing = 3.0;
constexpr qreal DecorationMiniButtonInset = 6.0;
constexpr qreal DecorationMemberGripMaximumWidth = 36.0;
constexpr qreal DecorationMemberGripMinimumWidth = 8.0;
constexpr qreal DecorationMemberControlClearance = 2.0;
// AGENT-CONTRACT: Three stoplights at one end, More at the other, and a
// centered minimum grip fit without overlap at this width. Container sizing
// must treat a layout below it as explicitly unsupported.
constexpr qreal DecorationMemberHandleMinimumWidth = 108.0;
// Qind Qompany "workshop issue" chrome: the livery stripe's width on the left
// edge of a title tab, and the cut of a contained-window handlebar's corner.
constexpr qreal DecorationLiveryStripeWidth = 4.0;
constexpr qreal DecorationMemberChamferCut = 5.0;

struct DecorationVisualStyle {
    QColor frameColor;
    QColor shadowColor;
    qreal frameWidth = 1.0;
    qreal cornerRadius = DecorationCornerRadius;
    qreal shadowExtent = 12.0;
    qreal shadowOpacity = 0.30;
    bool framed = true;
    // Chamfer chrome: the 45 degree cut, in logical pixels, of the top-left
    // corner (and the top-right one when chamferTopRight); 0 keeps round
    // corners. A chamfer style also has cornerRadius 0: the window body is
    // square because KWin cannot clip client content to a cut corner.
    // AGENT-GUARD: frame, tab, shadow and member handle all read this one
    // value; do not derive a cut anywhere else or the silhouettes disagree.
    qreal chamferCut = 0.0;
    bool chamferTopRight = false;
    // Urushi Lacquer Inlay (ADR-0465): adds a subtle inner metallic fillet on
    // smooth rounded frames when active.
    bool inlayFrame = false;
    bool pressFrame = false;
    QColor inlayColor;
};

// The flattened chrome the compositor publishes to every decoration as the
// `qindaqtChromePalette` dynamic property. Invalid authored colors mean
// "not authored": the classic rendering stays byte-identical.
struct DecorationChrome {
    QColor surface;
    QColor surfaceRaised;
    QColor border;
    QColor text;
    QColor textMuted;
    QColor close;
    QColor minimize;
    QColor maximize;
    QString buttonStyle = QStringLiteral("symbols");
    QColor titleBar;
    QColor titleBarInactive;
    QColor restore;
    // Arrangement (ADR-0129). An empty side keeps the pre-preference rule
    // (glyph and flat buttons right, every other style left); `buttons` is
    // all, minimize-close, or close; `titleAlignment` is center or left.
    // Defaults are omitted from the published map, so untouched chrome stays
    // byte-identical to what shipped before these fields existed.
    QString buttonSide;
    QString buttons = QStringLiteral("all");
    QString titleAlignment = QStringLiteral("center");
    // Independent geometry (ADR-0402). Empty follows the button style for
    // compatibility. Explicit tab is the BeOS left-hand title/control tab;
    // full-width spans the frame with any button style or color variant.
    QString titleShape;
    // Container identity emphasis (ADR-0139). `identityColor` is the owning
    // container's color and `memberFocused` marks the one focused member;
    // both arrive only for contained windows. An invalid color / false flag
    // is omitted from the published map, so neutral members keep today's
    // handlebar byte-identical.
    QColor identityColor;
    bool memberFocused = false;
    // Theming v2 material (ADR-0207). Every default reproduces the shipped
    // chrome, and toVariantMap omits defaults, so untouched themes publish a
    // byte-identical map.
    double titleOpacity = 1.0;
    bool titleBlur = false;
    bool titleHighlight = false;
    QColor titleTint;
    double cornerRadius = DecorationCornerRadius;
    double shadowExtent = 12.0;
    double shadowOpacity = 0.30;
    // grip, dots, or plain (contained-window handlebar, ADR-0131).
    QString handleStyle = QStringLiteral("grip");
    // Title-bar options (ADR-0264). Every default reproduces the shipped
    // chrome, and toVariantMap omits defaults.
    // Button cell and gap scales: the size and spacing options.
    double buttonScale = 1.0;
    double spacingScale = 1.0;
    // Title-bar height; 0 keeps the button style's own (24 for most).
    double titleHeight = 0.0;
    // Caption weight as a QFont::Weight value; 0 keeps the shipped weight
    // (DemiBold, Bold on the worn Luna bar).
    int titleWeight = 0;
    // Paint the window's application icon in front of the caption.
    bool appIcon = false;
    // Offer the roll-up button, the compositor's roll-up (ADR-0203).
    bool rollUpButton = false;
    // Title-bar double-click: empty leaves KWin's own action; otherwise
    // maximize, roll-up, or minimize, which the decoration runs itself. The
    // theme may author it (ADR-0268); the Appearance option overrides.
    QString titleDoubleClick;
    // ADR-0463: a maximized window gives its title rows to the content; the
    // compositor paints the bar over the content on demand. Published only
    // when true.
    bool maximizedTitleAutoHide = false;
    // Theme-authored (ADR-0268). minimizeRollsUp puts the roll-up control in
    // minimize's place, so minimizing iconifies to the desktop; titleWorn
    // false paints an authored title bar clean, without the ADR-0124 wear.
    bool minimizeRollsUp = false;
    bool titleWorn = true;
    // Qind Qompany corner language and title dressing. Empty = round / plain
    // and are omitted from the published map, so every other chrome stays
    // byte-identical. `livery` is the stripe colour (the document's liveryColor
    // or the theme accent).
    QString cornerStyle;
    QString titleDressing;
    QColor livery;
    // Chrome typography (ADR-0457): the QindaQt interface font the compositor
    // projects from fonts.family x fonts.pointSize x accessibility.textScale.
    // A zero point size means "no confirmed preference yet": the caption keeps
    // DecorationFrameVisual::font (KDecoration's) and the title bar keeps its
    // authored height. Defaults are omitted from the published map.
    QString fontFamily;
    double fontPointSize = 0.0;
    // The colour theme's accent, carried from the chrome palette so a
    // document with dressing `livery` and no liveryColor can fall back to it.
    // Not published: the compositor derives it from the same palette.
    QColor accent;
    // AGENT-NOTE: review/experiment switch, never published or authored: cut
    // the tab's top-right corner too. Ships false (top-left only).
    bool chamferTopRight = false;

    [[nodiscard]] bool chamfered() const { return cornerStyle == QLatin1String("chamfer"); }
    [[nodiscard]] bool inlayed() const { return cornerStyle == QLatin1String("inlay"); }
    [[nodiscard]] bool liveryDressing() const
    {
        return titleDressing == QLatin1String("livery") && livery.isValid();
    }
    [[nodiscard]] bool inlayDressing() const
    {
        return titleDressing == QLatin1String("inlay");
    }
    [[nodiscard]] bool pressed() const { return cornerStyle == QLatin1String("press"); }
    [[nodiscard]] bool pressDressing() const
    {
        return titleDressing == QLatin1String("press");
    }

    [[nodiscard]] static DecorationChrome
    fromChromePalette(const HybridChrome::ChromePalette &palette,
                      const Themes::ThemeSpec &theme);
    [[nodiscard]] static DecorationChrome fromTheme(const Themes::ThemeSpec &theme);
    // Tolerant: absent or mistyped keys keep the defaults, never fail.
    [[nodiscard]] static DecorationChrome fromVariantMap(const QVariantMap &map);
    [[nodiscard]] QVariantMap toVariantMap() const;

    [[nodiscard]] bool glyphChrome() const;
    [[nodiscard]] bool flatChrome() const;
    [[nodiscard]] bool wornLuna() const;
};

// The compositor's theme -> chrome palette derivation, shared so the preview
// derives the identical palette from a ThemeSpec.
[[nodiscard]] HybridChrome::ChromePalette
chromePaletteForTheme(const Themes::ThemeSpec &theme);

// More opens the window menu; it exists only on contained-window handlebars.
// RollUp rolls an independent window up to its icon (ADR-0203, ADR-0264).
enum class DecorationButtonKind { Close, Minimize, Maximize, More, RollUp };
enum class DecorationButtonSide { Left, Right };

struct DecorationButtonVisual {
    DecorationButtonKind kind = DecorationButtonKind::Close;
    QRectF geometry;
    bool visible = true;
    bool hovered = false;
    bool pressed = false;
};

// Value-only geometry shared by the preview painter and live KDecoration.
// `dragRegion` is the button-free native detach target; supported guarantees
// every control and the centered grip are in bounds and mutually disjoint.
struct DecorationMemberHandleLayout {
    QList<DecorationButtonVisual> buttons;
    QRectF grip;
    QRectF dragRegion;
    bool supported = false;
};

struct DecorationFrameVisual {
    QSizeF size;
    QString caption;
    QFont font;
    bool active = true;
    bool maximized = false;
    // Classic buttons reveal their glyphs only while any control is hovered.
    bool controlsHovered = false;
    // Maximize draws the restore glyph (window maximized or focus-maximized).
    bool restoreGlyph = false;
    // Paint the contained-window handlebar instead of the full title bar.
    bool memberHandle = false;
    // ADR-0139: this member is its container's focused member, so the
    // handlebar wears the chrome identity color. Carried on the frame (not
    // the chrome) because it is per-window live state, not theme data.
    bool memberFocused = false;
    // The window's application icon, painted when chrome.appIcon is set.
    QIcon icon;
};

// AGENT-CONTRACT: The painter and KDecoration input cutout use one tab width.
// A full-width result means the style has no transparent cutout.
[[nodiscard]] qreal decorationTitleTabWidth(const DecorationChrome &chrome,
                                            const DecorationFrameVisual &frame);
[[nodiscard]] QRegion decorationTransparentTitleRegion(const DecorationChrome &chrome,
                                                        const DecorationFrameVisual &frame);

[[nodiscard]] DecorationVisualStyle decorationVisualStyle(const QColor &border,
                                                          const QColor &surface,
                                                          bool maximized);
// The same style with the chrome's authored radius and shadow (ADR-0207).
[[nodiscard]] DecorationVisualStyle decorationVisualStyleFor(const DecorationChrome &chrome,
                                                             bool maximized);
// The theme-scaled corner radius the title and frame paint with: the chrome's
// authored radius for a floating window, zero when maximized.
[[nodiscard]] qreal decorationFrameRadius(const DecorationChrome &chrome, bool maximized);
// The cut of a chamfer chrome's title tab: cornerRadius clamped to half the
// title height; 0 for round chrome and for a maximized window (the screen
// corner is square).
[[nodiscard]] qreal decorationChamferCut(const DecorationChrome &chrome, bool maximized);
[[nodiscard]] QMarginsF decorationBorders(bool maximized);
// The title-bar height the chrome paints and the plugin reserves: the
// height option, else the button style's own, else DecorationTitleHeight.
// ADR-0457: grown to hold the chrome font, so larger text never clips.
[[nodiscard]] qreal decorationTitleHeight(const DecorationChrome &chrome);
// The title height before typography growth: option, style, or default.
[[nodiscard]] qreal decorationAuthoredTitleHeight(const DecorationChrome &chrome);
// Vertical breathing room added to the font's line height (ADR-0457).
constexpr qreal DecorationTitleFontPadding = 4.0;
// The caption font: the chrome's published interface font when present, else
// `fallback` (KDecoration's), always at the theme's caption weight. The Luna
// family override stays in paintDecorationCaption.
[[nodiscard]] QFont decorationCaptionFont(const DecorationChrome &chrome,
                                          const QFont &fallback);
[[nodiscard]] QMarginsF decorationBorders(const DecorationChrome &chrome, bool maximized);
[[nodiscard]] QMarginsF decorationResizeOnlyBorders(bool maximized,
                                                    bool containerMember);
// Button geometry exactly as the live decoration lays it out: the style's
// cell, gap and edge inset (ADR-0264) under the size and spacing options,
// centered in the title bar, on the side effectiveButtonSide resolves.
[[nodiscard]] QList<DecorationButtonVisual>
layoutDecorationButtons(const DecorationChrome &chrome, const QSizeF &size);
[[nodiscard]] QRectF decorationCaptionRect(const DecorationChrome &chrome,
                                           const QSizeF &size,
                                           const QList<DecorationButtonVisual> &buttons);

[[nodiscard]] QColor decorationTitleColor(const DecorationChrome &chrome, bool active);
[[nodiscard]] QColor decorationCaptionColor(const DecorationChrome &chrome, bool active);
[[nodiscard]] QColor decorationTextColor(const DecorationChrome &chrome, bool active);
[[nodiscard]] QColor decorationButtonFill(const DecorationChrome &chrome,
                                          DecorationButtonKind kind, bool active);
[[nodiscard]] QColor decorationButtonGlyphColor(const DecorationChrome &chrome,
                                                DecorationButtonKind kind, bool active);
[[nodiscard]] QColor decorationGlyphChromeColor(const DecorationChrome &chrome,
                                                DecorationButtonKind kind,
                                                bool restoreGlyph);
[[nodiscard]] quint32 decorationWearSeed(const QString &caption, qreal width);

void paintWornLunaTitle(QPainter &painter, const QRectF &bar,
                        const QColor &paintColor, quint32 seed);
void paintDecorationFrame(QPainter &painter, const QRectF &bounds,
                          const DecorationVisualStyle &style);
// Title fill (worn or classic), seam line, and frame outline.
void paintDecorationTitle(QPainter &painter, const DecorationChrome &chrome,
                          const DecorationFrameVisual &frame);
void paintDecorationButton(QPainter &painter, const DecorationChrome &chrome,
                           const DecorationFrameVisual &frame,
                           const DecorationButtonVisual &button);
void paintDecorationCaption(QPainter &painter, const DecorationChrome &chrome,
                            const DecorationFrameVisual &frame,
                            const QRectF &captionRect);
// The complete chrome in one call: title, frame, buttons, caption.
void paintDecoration(QPainter &painter, const DecorationChrome &chrome,
                     const DecorationFrameVisual &frame,
                     const QList<DecorationButtonVisual> &buttons);

// Arrangement (ADR-0129): an explicit buttonSide wins; otherwise the button
// style's own side (glyph and flat right, the lights left, ADR-0264).
[[nodiscard]] DecorationButtonSide effectiveButtonSide(const DecorationChrome &chrome);
// Visible actions in physical left-to-right order for the resolved side and
// button set: the right edge reads minimize, maximize, close; the left edge
// keeps Qinda macOS logical order close, minimize, maximize. The roll-up
// button (ADR-0264) sits at the inner end of either.
[[nodiscard]] QList<DecorationButtonKind>
decorationButtonKinds(const DecorationChrome &chrome);

// Contained-window handlebar (ADR-0131): stoplights on the effective button
// side with the visible set applied, and a "more" control that opens the
// window menu at the opposite end, all in miniature hit cells.
[[nodiscard]] DecorationMemberHandleLayout
layoutMemberHandle(const DecorationChrome &chrome, const QSizeF &size);
// Compatibility projection for callers that paint only the controls. New
// geometry consumers should retain the complete layout above.
[[nodiscard]] QList<DecorationButtonVisual>
layoutMemberHandleButtons(const DecorationChrome &chrome, const QSizeF &size);
// Handle bar, seam, frame outline, and the centered grip. Its buttons paint
// through paintDecorationButton with frame.memberHandle set.
void paintMemberHandle(QPainter &painter, const DecorationChrome &chrome,
                       const DecorationFrameVisual &frame);
// Identity emphasis for the focused member's handlebar (ADR-0139): the fill
// is the container identity color when this member is focused, else the
// neutral title surface; the ink (grip, "more" dots) switches light/dark to
// hold 4.5:1 against that fill.
[[nodiscard]] QColor decorationMemberHandleFillColor(const DecorationChrome &chrome,
                                                     const DecorationFrameVisual &frame);
[[nodiscard]] QColor decorationMemberHandleInkColor(const DecorationChrome &chrome,
                                                    const DecorationFrameVisual &frame);

} // namespace QindaQt::Decoration

// Preference keys, ChromePreferences and the chrome resolvers (see the header).
#include "qindaqt/decoration_painter/chrome_preferences.h"

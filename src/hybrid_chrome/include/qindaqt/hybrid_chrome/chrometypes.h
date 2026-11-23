// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "chromeidentity.h"
#include "chrometypeface.h"

#include <QColor>
#include <QHash>
#include <QMetaType>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QVector>

#include <functional>
#include <optional>

class QPainter;

namespace QindaQt::HybridChrome {
Q_NAMESPACE

enum class ButtonSide {
    Left,
    Right,
};
Q_ENUM_NS(ButtonSide)

enum class TabVisualDirection {
    LeftToRight,
    RightToLeft,
};
Q_ENUM_NS(TabVisualDirection)

enum class ButtonStyle {
    Symbols,
    TrafficLights,
};
Q_ENUM_NS(ButtonStyle)

// What a double-click on a container's shared title row does (ADR-0264).
// None keeps the row inert, as it shipped; the others run the container's
// own maximize/restore, roll-up, or minimize.
enum class TitleDoubleClickAction {
    None,
    Maximize,
    RollUp,
    Minimize,
};
Q_ENUM_NS(TitleDoubleClickAction)

// How a container's shared title row is arranged (ADR-0281): the shipped
// full-width row, or the Corner Bar split deck (see ChromeSplitDeck).
enum class ContainerTitleLayout {
    Classic,
    SplitDeck,
};
Q_ENUM_NS(ContainerTitleLayout)

enum class WindowAction {
    Close,
    Minimize,
    Maximize,
    Restore,
};
Q_ENUM_NS(WindowAction)

enum class ContainerControl {
    ToggleMemberTitles,
    ManagementMenu,
    // Rolls the whole container up to a compact, still-movable title strip or
    // unrolls it back to its saved frame. Deliberately distinct from
    // WindowAction::Minimize/Restore: shading never minimizes/hides members
    // and the container is never sent to the dock as one iconified entry.
    ToggleShade,
};
Q_ENUM_NS(ContainerControl)

enum class DividerOrientation {
    Vertical,
    Horizontal,
};
Q_ENUM_NS(DividerOrientation)

enum class HitKind {
    None,
    WindowButton,
    ContainerControl,
    Tab,
    Divider,
    MemberTitleDrag,
    OuterTitleDrag,
    OuterResize,
    Client,
};
Q_ENUM_NS(HitKind)

enum class DragPhase {
    Begin,
    Update,
    Commit,
    Cancel,
};
Q_ENUM_NS(DragPhase)

struct ChromePalette final
{
    QColor surface = QColor(QStringLiteral("#e7efec"));
    QColor surfaceRaised = QColor(QStringLiteral("#f7faf9"));
    QColor border = QColor(QStringLiteral("#9dafa9"));
    QColor text = QColor(QStringLiteral("#17231f"));
    QColor textMuted = QColor(QStringLiteral("#60716c"));
    QColor accent = QColor(QStringLiteral("#4daf98"));
    QColor close = QColor(QStringLiteral("#ff5f57"));
    QColor minimize = QColor(QStringLiteral("#febc2e"));
    QColor maximize = QColor(QStringLiteral("#28c840"));
    // Split-deck title tab colors (ADR-0281); optional, so isValid() ignores
    // them and an invalid color falls back to surfaceRaised.
    QColor titleBar;
    QColor titleBarInactive;

    [[nodiscard]] bool isValid(QString *error = nullptr) const;
};

// Theming v2 (ADR-0206/0188): how the shared row and outer frame are
// painted. Defaults reproduce the opaque chrome that shipped before.
struct ChromeMaterial final
{
    // 0.0 translucent .. 1.0 opaque, applied to the surface and title fills.
    qreal opacity = 1.0;
    // Optional vibrancy tint painted over the (blurred) backdrop first.
    QColor tint;
    // Hairline border strength 0.0 .. 1.0 (scales the identity frame alpha).
    qreal border = 1.0;
    // One-pixel inner catch light under the top edge of the shared row.
    bool highlight = false;
    // Rolled-up badge corners: true paints square corners (ADR-0207).
    bool squareBadge = false;
    // Qind Qompany "workshop issue": cutCorners cuts the outline 45 degrees
    // (square body; name tab, deck piece, cards and controls each lose one
    // corner); liveryTitle adds the focused name tab's 4 px stripe (identity
    // colour, else liveryColor) and inset line. Defaults paint round chrome.
    bool cutCorners = false;
    bool liveryTitle = false;
    // Urushi Lacquer Inlay (ADR-0465): satin lacquer sheen, tapered metallic
    // inlay rails on the focused name tab and active deck card, and subtle
    // perimeter metallic fillet. Fits existing struct padding before liveryColor.
    bool inlayChrome = false;
    // Kinetica Chroma Press (ADR-0466): bold 2px ink borders, tri-color
    // registration marks, halftone active header wash, and high-voltage
    // active split-pane graphic divider stamps. Fits existing padding.
    bool pressChrome = false;
    QColor liveryColor;

    friend bool operator==(const ChromeMaterial &, const ChromeMaterial &) = default;
};

struct ChromeRenderPlan;
struct WindowButtonGeometry;

// AGENT-CONTRACT: paints one container window button in a named style
// (ADR-0264). The decoration painter owns the named styles and supplies this
// through ChromeStyle, so containers draw exactly the buttons windows draw
// while this module never depends on it. ChromeRenderer calls it inside its
// clip; the callee must leave the QPainter state as it found it.
using ChromeButtonPainter =
    std::function<void(QPainter &painter, const ChromeRenderPlan &plan,
                       const WindowButtonGeometry &button, bool hovered, bool pressed,
                       bool glyphVisible)>;

struct ChromeStyle final
{
    ButtonSide buttonSide = ButtonSide::Right;
    TabVisualDirection tabDirection = TabVisualDirection::LeftToRight;
    ButtonStyle buttonStyle = ButtonStyle::Symbols;
    bool hoverGlyphs = false;
    ChromePalette palette;
    ChromeMaterial material;
    // Named window-button style (ADR-0264): its name and the painter that
    // draws it. An empty painter keeps the built-in plates of `buttonStyle`.
    QString namedButtonStyle;
    ChromeButtonPainter buttonPainter;
    // Button cell and gap overrides; an empty size or a negative gap keeps
    // the metrics. The layout never lets a cell outgrow the title row.
    QSizeF buttonSize;
    qreal buttonSpacing = -1.0;
    TitleDoubleClickAction titleDoubleClick = TitleDoubleClickAction::None;
    // Row arrangement and the split-deck glide in ms (the theme's
    // motionDuration; 0 under reduced motion), ADR-0281.
    ContainerTitleLayout titleLayout = ContainerTitleLayout::Classic;
    int deckMotionMs = 0;
    // The interface font every row, tab and badge paints and measures with
    // (ADR-0457); unset keeps the application default font.
    ChromeTypeface typeface;

    // AGENT-CONTRACT: Palette values come from the resolved theme. This
    // factory owns Qinda macOS behavior without duplicating theme color data.
    [[nodiscard]] static ChromeStyle qindaMacOS(ChromePalette palette);
    [[nodiscard]] static ChromeStyle standard(ButtonSide side, ChromePalette palette = {});
};

struct ChromeMetrics final
{
    qreal outerBorder = 1.0;
    qreal outerResizeMargin = 6.0;
    qreal cornerRadius = 12.0;
    // A grouped container has one compact shared row: traffic lights, tabs,
    // and the remaining outer drag region occupy this same vertical space.
    qreal titleBarHeight = 28.0;
    qreal tabStripHeight = 32.0;
    qreal titleHorizontalInset = 10.0;
    qreal buttonExtent = 14.0;
    qreal buttonSpacing = 8.0;
    qreal buttonClusterInset = 12.0;
    qreal containerControlExtent = 16.0;
    qreal containerControlSpacing = 6.0;
    qreal containerControlClusterInset = 10.0;
    qreal tabHorizontalInset = 8.0;
    qreal tabSpacing = 4.0;
    qreal tabMinimumWidth = 72.0;
    qreal tabMaximumWidth = 220.0;
    // Kept equal to QindaDecoration's compact native title bar until theme metrics
    // cross the compositor/decoration boundary as one resolved value.
    qreal memberTitleHeight = 24.0;
    qreal dividerVisualThickness = 2.0;
    qreal dividerHitThickness = 10.0;

    [[nodiscard]] bool isValid(QString *error = nullptr) const;
    [[nodiscard]] qreal physicalHairline(qreal devicePixelRatio) const;
};

struct ChromeTabSpec final
{
    QString tabId;
    QString title;
    bool active = false;
};

struct ChromeMemberSpec final
{
    QString memberId;
    QString title;
    // AGENT-CONTRACT: This is the constraint solver's actual windowFrame,
    // never its gap-filling tileFrame. Native KDecoration owns every pixel in
    // the member title bar, including fixed/max-size centering slack.
    QRectF windowRect;
    // Focus is sampled from KWin's active native member, not from the
    // selected page. The shared renderer may use this for a paint-only cue
    // outside the transparent member frame.
    bool focused = false;
};

struct ChromeDividerSpec final
{
    QString dividerId;
    DividerOrientation orientation = DividerOrientation::Vertical;
    qreal position = 0.0;
    qreal spanStart = 0.0;
    qreal spanEnd = 0.0;
};

struct ChromeLayoutRequest final
{
    // AGENT-CONTRACT: All rectangles and divider coordinates share the outer
    // frame's logical coordinate system; platform adapters convert only once.
    QString containerId;
    QRectF outerRect;
    qreal devicePixelRatio = 1.0;
    bool maximized = false;
    // Whole-container roll-up state; see ContainerControl::ToggleShade. Does
    // not change how members/tabs are computed here, only whether the
    // optional containerTitle is painted (shaded always shows it when set).
    bool shaded = false;
    // AGENT-CONTRACT: These values are a snapshot of KWin focus ownership.
    // A container can retain an active page while another window owns focus.
    bool containerFocused = false;
    bool memberTitlesVisible = true;
    // The container's own name (ADR-0281): the rename, else "Container";
    // never a member's application title. Empty paints no title.
    QString containerTitle;
    // True while `containerTitle` is the default name (painted muted).
    bool containerTitleIsGenerated = false;
    // Caller-measured advance of `containerTitle` (ChromeSplitDeck::
    // titleTextWidth); 0 is unmeasured, and a split-deck tab takes its share.
    qreal containerTitleWidth = 0.0;
    // The resolved rolled-up badge label and its measured width in logical
    // pixels (ADR-0207). Only a shaded request sets them; an unshaded request
    // leaves them empty and zero.
    //
    // AGENT-CONTRACT: the *caller* resolves and measures, because the badge's
    // strip frame has to be sized before any painter exists — that is the
    // whole reason the label is not recomputed inside paint(). Build both with
    // ChromeShadedBadge::resolveLabel() and ::labelWidthFor() so the width the
    // strip reserves and the text the badge paints can never disagree. A zero
    // width falls back to the label minimum, never to a fixed guess.
    QString badgeLabelText;
    qreal badgeLabelWidth = 0.0;
    // Container identity and keyboard-hint inputs (CONTRACTS §2.4,
    // ADR-0139). An invalid identityColor means "derive every identity shade
    // from the theme accent"; a missing or empty tabTitleOverrides entry
    // keeps the derived tab title; indexBadge 0 hides the badge.
    QColor identityColor;
    QHash<QString, QString> tabTitleOverrides;
    int indexBadge = 0;
    ChromeMetrics metrics;
    ChromeStyle style;
    QVector<ChromeTabSpec> tabs;
    QVector<ChromeMemberSpec> members;
    QVector<ChromeDividerSpec> dividers;
};

struct WindowButtonGeometry final
{
    WindowAction action = WindowAction::Close;
    QRectF rect;
    QColor fillColor;
    QString hoverGlyph;
    bool glyphVisibleWhenIdle = true;
};

struct ContainerControlGeometry final
{
    ContainerControl control = ContainerControl::ToggleMemberTitles;
    QRectF rect;
    bool checked = false;
};

struct TabGeometry final
{
    QString tabId;
    QString title;
    qsizetype logicalIndex = -1;
    QRectF rect;
    bool active = false;
    // Split-deck card depth (ADR-0281): 0 is the front; the smallest depth
    // wins overlaps for hit and paint. See ChromeSplitDeck::VisibleDepth.
    int deckDepth = 0;
};

struct MemberGeometry final
{
    QString memberId;
    QString title;
    QRectF windowRect;
    // Geometry-only native-decoration locator. The shared renderer may use it
    // for modified-pointer target resolution, but must neither paint nor mask
    // this region into the overlay.
    QRectF titleDragRect;
    bool focused = false;
};

struct DividerGeometry final
{
    QString dividerId;
    DividerOrientation orientation = DividerOrientation::Vertical;
    QRectF visualRect;
    QRectF hitRect;
};

struct ChromeRenderPlan final
{
    QString containerId;
    qreal devicePixelRatio = 1.0;
    qreal borderHairline = 1.0;
    bool maximized = false;
    bool shaded = false;
    bool containerFocused = false;
    bool memberTitlesVisible = true;
    QString containerTitle;
    // See ChromeLayoutRequest::containerTitleIsGenerated (ADR-0168).
    bool containerTitleIsGenerated = false;
    // Identity inputs echoed onto the plan (CONTRACTS §2.4) plus the shades
    // derived once here, so renderer, badge, and preview all paint the same
    // values (ADR-0139).
    QColor identityColor;
    int indexBadge = 0;
    ChromeIdentityShades identity;
    ChromeMetrics metrics;
    ChromeStyle style;
    QRectF outerFrame;
    QRectF outerTitleBar;
    QRectF outerTitleDragRect;
    QRectF tabStrip;
    QRectF contentRect;
    QVector<WindowButtonGeometry> buttons;
    QVector<ContainerControlGeometry> controls;
    // AGENT-GUARD: Keep stable logical order. RTL changes rect assignment only;
    // reversing this vector corrupts keyboard traversal and persisted indices.
    QVector<TabGeometry> tabs;
    QVector<MemberGeometry> members;
    QVector<DividerGeometry> dividers;
    bool tabsOverflowed = false;
    // Split-deck pieces (ADR-0281), empty otherwise: the two painted parts
    // of the row (outer border included; between them is the gap) and the
    // name's rect inside the title tab.
    QRectF titleTab;
    QRectF deckPiece;
    QRectF titleLabelRect;
    // Rolled-up badge extras (ADR-0139): the badge label rect (foremost tab
    // and container name), the pill overflow count behind "+N", and the
    // keyboard selection chip rect. Empty/zero when not shown.
    QRectF badgeLabelRect;
    // The resolved label the badge paints, echoed from the request so paint()
    // never re-derives it (ADR-0207).
    QString badgeLabelText;
    int badgeOverflowCount = 0;
    QRectF indexBadgeRect;
};

struct ChromeHitTarget final
{
    HitKind kind = HitKind::None;
    QString stableId;
    qsizetype logicalIndex = -1;
    std::optional<WindowAction> action;
    Qt::Edges resizeEdges;
    std::optional<ContainerControl> containerControl;
    // ADR-0139: the target lives on a shaded container's rolled-up badge, so
    // pointer interactions also carry the unroll-to-it semantics (a pill
    // click unrolls to that tab; a badge double-click unrolls).
    bool fromShadedBadge = false;
    // ADR-0281: on a split-deck deck a plain wheel steps tabs, not roll-up.
    bool wheelStepsTabs = false;

    [[nodiscard]] bool isInteractive() const { return kind != HitKind::None; }
    friend bool operator==(const ChromeHitTarget &, const ChromeHitTarget &) = default;
};

struct ChromeDragEvent final
{
    ChromeHitTarget target;
    DragPhase phase = DragPhase::Update;
    QPointF globalPosition;
    // Total logical displacement from the original press. A consumer can
    // derive incremental motion without inheriting QWidget pointer state.
    QPointF delta;

    friend bool operator==(const ChromeDragEvent &, const ChromeDragEvent &) = default;
};

struct ChromePaintState final
{
    bool controlsHovered = false;
    ChromeHitTarget hoveredTarget;
    ChromeHitTarget pressedTarget;
};

} // namespace QindaQt::HybridChrome

Q_DECLARE_METATYPE(QindaQt::HybridChrome::ChromeHitTarget)
Q_DECLARE_METATYPE(QindaQt::HybridChrome::ChromeDragEvent)
Q_DECLARE_METATYPE(QindaQt::HybridChrome::WindowAction)
Q_DECLARE_METATYPE(QindaQt::HybridChrome::ContainerControl)

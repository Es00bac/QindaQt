// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindadecoration.h"

#include "qindabutton.h"
#include "qindadecorationvisuals.h"
#include "qindawindowcontextmenu.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationButtonGroup>
#include <KDecoration3/DecorationSettings>
#include <KPluginFactory>

#include <QDynamicPropertyChangeEvent>
#include <QFontMetricsF>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>

#include <utility>

K_PLUGIN_FACTORY_WITH_JSON(
    QindaDecorationFactory,
    "qindaqt-decoration.json",
    registerPlugin<QindaQt::Decoration::QindaDecoration>();
    registerPlugin<QindaQt::Decoration::QindaButton>();)

namespace QindaQt::Decoration {

QindaDecoration::QindaDecoration(QObject *parent, const QVariantList &args)
    : KDecoration3::Decoration(parent, args)
{
}

QindaDecoration::~QindaDecoration() = default;

bool QindaDecoration::memberFocusMaximized() const
{
    // AGENT-CONTRACT: The compositor owns this process-local presentation
    // property. It deliberately does not alter KWin's maximize state because
    // that would let one grouped member escape the committed layout.
    return property("qindaqtMemberFocusMode").toString()
        == QStringLiteral("maximized");
}

bool QindaDecoration::containerMember() const
{
    // AGENT-CONTRACT: the compositor's member policy owns this process-local
    // marker and rewrites it on every membership change (kwinmemberpolicy).
    return property("qindaqtContainerMember").toBool();
}

bool QindaDecoration::init()
{
    createButtons();
    createContextMenu();
    m_initialized = true;
    updateGeometry();

    connect(window(), &KDecoration3::DecoratedWindow::widthChanged,
            this, &QindaDecoration::updateGeometry);
    connect(window(), &KDecoration3::DecoratedWindow::heightChanged,
            this, &QindaDecoration::updateGeometry);
    connect(window(), &KDecoration3::DecoratedWindow::maximizedChanged,
            this, &QindaDecoration::updateGeometry);
    // AGENT-GUARD: the title text, icon and font change the BeOS tab width.
    // Repaint alone leaves the KWin input cutout at the old width.
    connect(window(), &KDecoration3::DecoratedWindow::captionChanged,
            this, &QindaDecoration::updateGeometry);
    connect(window(), &KDecoration3::DecoratedWindow::iconChanged,
            this, &QindaDecoration::updateGeometry);
    connect(settings().get(), &KDecoration3::DecorationSettings::fontChanged,
            this, &QindaDecoration::updateGeometry);
    connect(window(), &KDecoration3::DecoratedWindow::activeChanged,
            this, &QindaDecoration::updateVisualStyle);
    connect(window(), &KDecoration3::DecoratedWindow::paletteChanged,
            this, &QindaDecoration::updateVisualStyle);
    connect(window(), &KDecoration3::DecoratedWindow::scaleChanged,
            this, &QindaDecoration::updateGeometry);
    return true;
}

bool QindaDecoration::event(QEvent *event)
{
    const bool handled = KDecoration3::Decoration::event(event);
    if (m_initialized && event->type() == QEvent::DynamicPropertyChange) {
        const auto *change = static_cast<QDynamicPropertyChangeEvent *>(event);
        if (change->propertyName() == QByteArrayLiteral("qindaqtChromePalette")) {
            // AGENT-NOTE: the palette map arrives after init(), so the glyph
            // button group is (re)built here rather than in createButtons.
            // The map also carries the title height, button metrics and
            // radius (ADR-0207, ADR-0264), so the geometry is refreshed too.
            reconcileButtons();
            updateGeometry();
        } else if (change->propertyName() == QByteArrayLiteral("qindaqtContainerMember")) {
            // A member switches between the full title bar and the handlebar
            // (ADR-0131), which changes its buttons as well as its geometry.
            reconcileButtons();
            updateGeometry();
        } else if (change->propertyName()
                   == QByteArrayLiteral("qindaqtTitleOverlayRevealed")) {
            // ADR-0463: the compositor dropped the hidden bar or put it away;
            // only then is there a title to drag, wheel or double-click.
            updateGeometry();
        } else if (change->propertyName() == QByteArrayLiteral("qindaqtMemberIdentity")) {
            // Container identity emphasis is paint-only (ADR-0139): the
            // member frame, buttons, and geometry never change with it.
            update();
        }
    }
    return handled;
}

void QindaDecoration::paint(QPainter *painter, const QRectF &repaintArea)
{
    Q_UNUSED(repaintArea)
    if (!painter) {
        return;
    }
    painter->save();
    painter->fillRect(rect(), Qt::transparent);

    // AGENT-CONTRACT: the shared painter is the renderer (ADR-0127); this
    // method only gathers live window state. The Settings preview feeds the
    // same functions, so what it shows is what this paints.
    const auto chrome = chromeState();
    auto frame = frameState();
    // ADR-0139: the member-focus flag arrives with the chrome map but paints
    // through the frame, so the handlebar helpers read one place.
    frame.memberFocused = chrome.memberFocused;
    if (frame.memberHandle) {
        // Contained windows keep only the handlebar (ADR-0131): no caption,
        // because the container's tabs already name the page.
        paintMemberHandle(*painter, chrome, frame);
        if (m_leftButtons) {
            m_leftButtons->paint(painter, repaintArea);
        }
        if (m_rightButtons) {
            m_rightButtons->paint(painter, repaintArea);
        }
        painter->restore();
        return;
    }
    paintDecorationTitle(*painter, chrome, frame);

    if (m_leftButtons) {
        m_leftButtons->paint(painter, repaintArea);
    }
    if (m_rightButtons) {
        m_rightButtons->paint(painter, repaintArea);
    }

    const qreal captionLeft = m_leftButtons
        ? m_leftButtons->geometry().right() + 18.0
        : 12.0;
    const qreal captionRight = m_rightButtons
        ? m_rightButtons->pos().x() - 10.0
        : size().width() - 18.0;
    // An auto-hidden bar reserves no border (ADR-0463), so its caption takes
    // the height the bar is painted with.
    const QRectF captionRect(captionLeft, 0.0,
                             qMax(0.0, captionRight - captionLeft),
                             frame.maximized && chrome.maximizedTitleAutoHide
                                 ? decorationTitleHeight(chrome) : borderTop());
    paintDecorationCaption(*painter, chrome, frame, captionRect);
    painter->restore();
}

DecorationChrome QindaDecoration::chromeState() const
{
    auto chrome = DecorationChrome::fromVariantMap(
        property("qindaqtChromePalette").toMap());
    // AGENT-CONTRACT: the session's member-chrome publisher owns this
    // process-local per-window map (container identity color + focused
    // member flag, ADR-0139). It is separate from qindaqtChromePalette so
    // the theme publisher and the topology publisher never overwrite each
    // other's keys.
    const auto memberIdentity = property("qindaqtMemberIdentity").toMap();
    if (!chrome.identityColor.isValid()) {
        chrome.identityColor = memberIdentity.value(QStringLiteral("identityColor"))
                                   .value<QColor>();
    }
    chrome.memberFocused = chrome.memberFocused
        || memberIdentity.value(QStringLiteral("focused")).toBool();
    // Windows without a published chrome map (compositor not yet attached)
    // paint from the window palette, exactly as before the shared painter.
    const auto group = window()->isActive() ? QPalette::Active : QPalette::Inactive;
    const auto &palette = window()->palette();
    if (!chrome.surface.isValid()) {
        chrome.surface = palette.color(group, QPalette::Window);
    }
    if (!chrome.surfaceRaised.isValid()) {
        chrome.surfaceRaised = palette.color(group, QPalette::Window);
    }
    if (!chrome.border.isValid()) {
        chrome.border = palette.color(group, QPalette::Mid);
    }
    if (!chrome.text.isValid()) {
        chrome.text = palette.color(group, QPalette::WindowText);
    }
    if (!chrome.textMuted.isValid()) {
        chrome.textMuted = palette.color(group, QPalette::WindowText);
    }
    for (QColor *button : {&chrome.close, &chrome.minimize, &chrome.maximize}) {
        if (!button->isValid()) {
            *button = palette.color(group, QPalette::Button);
        }
    }
    return chrome;
}

DecorationFrameVisual QindaDecoration::frameState() const
{
    DecorationFrameVisual frame;
    frame.size = size();
    frame.caption = window()->caption();
    frame.font = settings()->font();
    frame.active = window()->isActive();
    frame.maximized = window()->isMaximized();
    frame.controlsHovered = m_controlsHovered;
    frame.restoreGlyph = window()->isMaximized() || memberFocusMaximized();
    frame.memberHandle = containerMember();
    frame.icon = window()->icon();
    return frame;
}

void QindaDecoration::updateControlHover()
{
    bool hovered = false;
    if (m_leftButtons) {
        for (const auto *button : m_leftButtons->buttons()) {
            hovered = hovered || button->isHovered();
        }
    }
    if (m_rightButtons) {
        for (const auto *button : m_rightButtons->buttons()) {
            hovered = hovered || button->isHovered();
        }
    }
    if (hovered != m_controlsHovered) {
        m_controlsHovered = hovered;
        update();
    }
}

namespace {

QString buttonArrangementKey(const DecorationChrome &chrome, bool member)
{
    QStringList parts{member ? QStringLiteral("member") : QStringLiteral("window"),
                      effectiveButtonSide(chrome) == DecorationButtonSide::Right
                          ? QStringLiteral("right") : QStringLiteral("left"),
                      chrome.buttonStyle};
    for (const auto kind : decorationButtonKinds(chrome)) {
        parts.append(QString::number(static_cast<int>(kind)));
    }
    return parts.join(QLatin1Char(':'));
}

} // namespace

void QindaDecoration::createButtons()
{
    const auto chrome = chromeState();
    const bool member = containerMember();
    const bool right = effectiveButtonSide(chrome) == DecorationButtonSide::Right;
    // AGENT-CONTRACT: the shared painter owns the arrangement (ADR-0129):
    // side, physical order (Qinda macOS keeps close, minimize, maximize on
    // the left; the right edge reads minimize, maximize, close), and the
    // visible set. The outer-chrome model reverses only tab visual placement,
    // never these actions or member identity.
    // AGENT-GUARD: The Position constructor imports KWin's configured button
    // list. We author the full theme arrangement below, so using it paints a
    // second set whose side varies with each machine's kwinrc.
    auto *stoplights = new KDecoration3::DecorationButtonGroup(this);
    for (const auto kind : decorationButtonKinds(chrome)) {
        if (member && kind == DecorationButtonKind::RollUp) {
            // A handlebar never offers roll-up: its wheel rolls the container.
            continue;
        }
        if (auto *button = QindaButton::createForKind(kind, this, stoplights)) {
            if (kind == DecorationButtonKind::RollUp) {
                connect(button, &KDecoration3::DecorationButton::clicked, this,
                        [this](Qt::MouseButton) { requestRollUp(); });
            }
            stoplights->addButton(button);
        }
    }
    if (right) {
        m_rightButtons = stoplights;
    } else {
        m_leftButtons = stoplights;
    }
    if (member) {
        // Contained windows (ADR-0131) add a "more" control at the opposite
        // end; it opens the QindaQt window menu with every other action.
        auto *more = new KDecoration3::DecorationButtonGroup(this);
        if (auto *button = QindaButton::create(KDecoration3::DecorationButtonType::Custom,
                                               this, more)) {
            connect(button, &KDecoration3::DecorationButton::clicked, this,
                    [this, button](Qt::MouseButton) {
                        showContextMenu(button->geometry().bottomLeft());
                    });
            more->addButton(button);
        }
        if (right) {
            m_leftButtons = more;
        } else {
            m_rightButtons = more;
        }
    }
    m_buttonArrangement = buttonArrangementKey(chrome, member);
}

void QindaDecoration::reconcileButtons()
{
    if (buttonArrangementKey(chromeState(), containerMember()) == m_buttonArrangement) {
        return;
    }
    delete m_leftButtons;
    m_leftButtons = nullptr;
    delete m_rightButtons;
    m_rightButtons = nullptr;
    createButtons();
    updateGeometry();
}

void QindaDecoration::createContextMenu()
{
    m_contextMenu = std::make_unique<QindaWindowContextMenu>(
        [this](WindowContextCommand command) {
            switch (command) {
            case WindowContextCommand::Minimize:
                requestMinimize();
                break;
            case WindowContextCommand::ToggleMaximized:
                requestToggleMaximization(Qt::LeftButton);
                break;
            case WindowContextCommand::ToggleShaded:
                requestToggleShade();
                break;
            case WindowContextCommand::ToggleAllWorkspaces:
                requestToggleOnAllDesktops();
                break;
            case WindowContextCommand::ToggleKeepAbove:
                requestToggleKeepAbove();
                break;
            case WindowContextCommand::ToggleKeepBelow:
                requestToggleKeepBelow();
                break;
            case WindowContextCommand::Close:
                requestClose();
                break;
            }
        });
}

void QindaDecoration::showContextMenu(const QPointF &position)
{
    if (!m_contextMenu) {
        return;
    }
    QPalette menuPalette = m_contextMenu->palette();
    menuPalette.setColor(QPalette::Window,
                         paletteColor("surface", QPalette::Window, QPalette::Active));
    menuPalette.setColor(QPalette::Base,
                         paletteColor("surfaceRaised", QPalette::Base, QPalette::Active));
    menuPalette.setColor(QPalette::Text,
                         paletteColor("text", QPalette::Text, QPalette::Active));
    menuPalette.setColor(QPalette::WindowText,
                         paletteColor("text", QPalette::WindowText, QPalette::Active));
    menuPalette.setColor(QPalette::ButtonText,
                         paletteColor("text", QPalette::ButtonText, QPalette::Active));
    menuPalette.setColor(QPalette::PlaceholderText,
                         paletteColor("textMuted", QPalette::PlaceholderText,
                                      QPalette::Active));
    menuPalette.setColor(QPalette::Highlight,
                         paletteColor("accent", QPalette::Highlight, QPalette::Active));
    menuPalette.setColor(QPalette::HighlightedText,
                         paletteColor("accentText", QPalette::HighlightedText,
                                      QPalette::Active));
    m_contextMenu->setPalette(menuPalette);
    m_contextMenu->prepare({
        .canMinimize = window()->isMinimizeable(),
        .canMaximize = window()->isMaximizeable(),
        .maximized = window()->isMaximized(),
        .canShade = window()->isShadeable(),
        .shaded = window()->isShaded(),
        .onAllWorkspaces = window()->isOnAllDesktops(),
        .keepAbove = window()->isKeepAbove(),
        .keepBelow = window()->isKeepBelow(),
        .canClose = window()->isCloseable(),
    });

    KDecoration3::Positioner positioner;
    positioner.setAnchorRect(QRectF(position, QSizeF(1.0, 1.0)));
    popup(positioner, m_contextMenu.get());
}

void QindaDecoration::updateVisualStyle()
{
    // The chrome map carries the decoration theme's radius, shadow and title
    // material (ADR-0207); a v1 theme resolves to the shipped constants.
    auto style = decorationVisualStyleFor(chromeState(), window()->isMaximized());
    if (containerMember()) {
        // A chamfer chrome keeps its square body (cornerRadius 0) and cuts the
        // handlebar's corner instead.
        style.cornerRadius = style.chamferCut > 0.0 || chromeState().chamfered()
            ? 0.0 : DecorationMemberCornerRadius;
        if (chromeState().chamfered()) {
            style.chamferCut = window()->isMaximized() ? 0.0 : DecorationMemberChamferCut;
        }
    }
    setShadow(createDecorationShadow(style, chromeState(), frameState()));
    update();
}

QColor QindaDecoration::titleColor() const
{
    return decorationTitleColor(chromeState(), window()->isActive());
}

QColor QindaDecoration::captionColor() const
{
    return decorationCaptionColor(chromeState(), window()->isActive());
}

QColor QindaDecoration::textColor() const
{
    return decorationTextColor(chromeState(), window()->isActive());
}

bool QindaDecoration::glyphChrome() const
{
    return chromeState().glyphChrome();
}

bool QindaDecoration::wornLunaChrome() const
{
    return chromeState().wornLuna();
}

QColor QindaDecoration::authoredColor(const char *key) const
{
    const auto map = property("qindaqtChromePalette").toMap();
    const auto color = map.value(QString::fromLatin1(key)).value<QColor>();
    return color.isValid() ? color : QColor();
}

QColor QindaDecoration::glyphChromeColor(
    KDecoration3::DecorationButtonType type) const
{
    return decorationGlyphChromeColor(chromeState(), buttonKind(type),
                                      window()->isMaximized() || memberFocusMaximized());
}

quint32 QindaDecoration::wearSeed() const
{
    return decorationWearSeed(window()->caption(), size().width());
}

QColor QindaDecoration::paletteColor(const char *key,
                                     QPalette::ColorRole fallbackRole,
                                     QPalette::ColorGroup group) const
{
    const auto map = property("qindaqtChromePalette").toMap();
    const auto color = map.value(QString::fromLatin1(key)).value<QColor>();
    return color.isValid() ? color : window()->palette().color(group, fallbackRole);
}

QColor QindaDecoration::buttonColor(KDecoration3::DecorationButtonType type) const
{
    return decorationButtonFill(chromeState(), buttonKind(type), window()->isActive());
}

QColor QindaDecoration::buttonGlyphColor(KDecoration3::DecorationButtonType type) const
{
    return decorationButtonGlyphColor(chromeState(), buttonKind(type),
                                      window()->isActive());
}

KDecoration3::DecorationButtonType QindaDecoration::buttonType(DecorationButtonKind kind)
{
    switch (kind) {
    case DecorationButtonKind::Close:
        return KDecoration3::DecorationButtonType::Close;
    case DecorationButtonKind::Minimize:
        return KDecoration3::DecorationButtonType::Minimize;
    case DecorationButtonKind::Maximize:
        return KDecoration3::DecorationButtonType::Maximize;
    case DecorationButtonKind::More:
    case DecorationButtonKind::RollUp:
        return KDecoration3::DecorationButtonType::Custom;
    }
    return KDecoration3::DecorationButtonType::Close;
}

DecorationButtonKind QindaDecoration::buttonKind(KDecoration3::DecorationButtonType type)
{
    switch (type) {
    case KDecoration3::DecorationButtonType::Close:
        return DecorationButtonKind::Close;
    case KDecoration3::DecorationButtonType::Minimize:
        return DecorationButtonKind::Minimize;
    case KDecoration3::DecorationButtonType::Custom:
        return DecorationButtonKind::More;
    default:
        return DecorationButtonKind::Maximize;
    }
}

} // namespace QindaQt::Decoration

#include "qindadecoration.moc"

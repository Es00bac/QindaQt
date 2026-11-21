// SPDX-License-Identifier: GPL-3.0-or-later
#include "kwinwindowtitleoverlay.h"

#include <KDecoration3/Decoration>

#include <compositor.h>
#include <core/output.h>
#include <input_event.h>
#include <scene/imageitem.h>
#include <scene/itemrenderer.h>
#include <scene/windowitem.h>
#include <scene/workspacescene.h>
#include <window.h>
#include <workspace.h>

#include <QCoreApplication>
#include <QHoverEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace QindaQt::Compositor::KWinIntegration {
namespace {

constexpr auto OverlayHeightProperty = "qindaqtTitleOverlayHeight";
constexpr auto OverlayRevealedProperty = "qindaqtTitleOverlayRevealed";
// Logical rows of soft shadow under the dropped bar, so it reads as lying
// over the content rather than as part of it.
constexpr qreal ShadowRows = 6.0;

// KWin runs an interactive move or resize of this window itself.
bool movedByKWin(const KWin::Window *window)
{
    return window->isInteractiveMove() || window->isInteractiveResize();
}

bool paintableInCurrentContext(const KWin::Window *window)
{
    return window && !window->isDeleted() && window->isOnCurrentActivity()
        && window->isOnCurrentDesktop() && !window->isMinimized() && !window->isHidden()
        && !window->isHiddenByShowDesktop() && window->readyForPainting();
}

} // namespace

KWinWindowTitleOverlay::KWinWindowTitleOverlay(QObject *parent)
    : QObject(parent)
{
}

KWinWindowTitleOverlay::~KWinWindowTitleOverlay()
{
    hide();
}

qreal KWinWindowTitleOverlay::hiddenTitleHeight(const KWin::Window *window)
{
    if (!window || window->isDeleted() || window->maximizeMode() != KWin::MaximizeFull) {
        return 0.0;
    }
    const auto *decoration = window->decoration();
    if (!decoration) {
        return 0.0;
    }
    bool ok = false;
    const qreal height = decoration->property(OverlayHeightProperty).toDouble(&ok);
    return ok && std::isfinite(height) && height > 0.0 ? height : 0.0;
}

KWin::Window *KWinWindowTitleOverlay::inputOwnerAt(const QPointF &position)
{
    auto *const workspace = KWin::workspace();
    if (!workspace) {
        return nullptr;
    }
    const auto &stack = workspace->stackingOrder();
    for (auto iterator = stack.crbegin(); iterator != stack.crend(); ++iterator) {
        if (paintableInCurrentContext(*iterator) && (*iterator)->hitTest(position)) {
            return *iterator;
        }
    }
    return nullptr;
}

bool KWinWindowTitleOverlay::show(KWin::Window *window, qreal bandOffset)
{
    const qreal height = hiddenTitleHeight(window);
    auto *const decoration = window ? window->decoration() : nullptr;
    auto *const windowItem = window ? window->windowItem() : nullptr;
    auto *const scene = KWin::Compositor::self() ? KWin::Compositor::self()->scene() : nullptr;
    if (height <= 0.0 || !decoration || !windowItem || !scene || !scene->renderer()) {
        return false;
    }
    if (m_window != window || m_decoration != decoration) {
        hide();
    }
    if (!m_item) {
        m_item = scene->renderer()->createImageItem(windowItem);
        if (!m_item) {
            return false;
        }
        // WindowItem's own content sits at z=0; a positive child paints over
        // the client while the window's stack slot keeps other windows,
        // popups and panels above the bar.
        m_item->setZ(1);
        m_pushedKey = 0;
        m_pushedCrop = -1;
    }
    const bool fresh = m_window != window;
    m_window = window;
    m_decoration = decoration;
    m_titleHeight = height;
    m_bandOffset = std::max(0.0, bandOffset);
    if (fresh) {
        m_progress = 0.0;
        // AGENT-GUARD: closed() is emitted before KWin destroys the
        // WindowItem this image is a child of; the image must be gone by
        // then, so this connection stays direct.
        connect(window, &KWin::Window::closed, this, [this] {
            dropItem();
            Q_EMIT invalidated();
        }, Qt::DirectConnection);
        connect(window, &KWin::Window::decorationChanged, this,
                &KWinWindowTitleOverlay::invalidated);
        connect(window, &KWin::Window::maximizedChanged, this,
                &KWinWindowTitleOverlay::invalidated);
        connect(window, &KWin::Window::frameGeometryChanged, this,
                &KWinWindowTitleOverlay::scheduleRender);
        connect(window, &KWin::Window::outputChanged, this,
                &KWinWindowTitleOverlay::scheduleRender);
        connect(decoration, &KDecoration3::Decoration::damaged, this,
                &KWinWindowTitleOverlay::scheduleRender);
        // Leaving auto-hide mode (or a new bar height) changes the borders.
        connect(decoration, &KDecoration3::Decoration::bordersChanged, this,
                &KWinWindowTitleOverlay::invalidated);
        decoration->setProperty(OverlayRevealedProperty, true);
    }
    render();
    updateItem();
    return true;
}

void KWinWindowTitleOverlay::setProgress(qreal progress)
{
    progress = std::clamp(progress, 0.0, 1.0);
    if (qFuzzyCompare(progress + 1.0, m_progress + 1.0)) {
        return;
    }
    m_progress = progress;
    updateItem();
}

void KWinWindowTitleOverlay::raiseBandOffset(qreal bandOffset)
{
    if (bandOffset > m_bandOffset) {
        m_bandOffset = bandOffset;
        updateItem();
    }
}

void KWinWindowTitleOverlay::hide()
{
    setHovered(false);
    if (m_window) {
        disconnect(m_window, nullptr, this, nullptr);
        // A press this class forwarded and never saw released (the bar was
        // taken away under it) must not leave KWin waiting for a title drag.
        if (m_pressedButtons.testFlag(Qt::LeftButton) && !m_window->isDeleted()
            && !movedByKWin(m_window)) {
            m_window->processDecorationButtonRelease(Qt::LeftButton);
        }
    }
    if (m_decoration) {
        disconnect(m_decoration, nullptr, this, nullptr);
        m_decoration->setProperty(OverlayRevealedProperty, QVariant());
    }
    setPressedButtons(Qt::NoButton);
    dropItem();
    m_window.clear();
    m_decoration.clear();
    m_image = {};
    m_progress = 0.0;
    m_bandOffset = 0.0;
    m_titleHeight = 0.0;
}

void KWinWindowTitleOverlay::releaseSceneItems() noexcept
{
    dropItem();
}

void KWinWindowTitleOverlay::dropItem() noexcept
{
    if (m_item) {
        m_item->setVisible(false);
        m_item->setParentItem(nullptr);
        m_item.reset();
    }
    m_pushedKey = 0;
    m_pushedCrop = -1;
}

KWin::Window *KWinWindowTitleOverlay::window() const
{
    return m_window;
}

QRectF KWinWindowTitleOverlay::band() const
{
    if (!m_window || !m_decoration) {
        return {};
    }
    const QRectF frame = m_window->frameGeometry();
    return {frame.left(), frame.top() + m_bandOffset, frame.width(), m_titleHeight};
}

bool KWinWindowTitleOverlay::ownsPointerAt(const QPointF &position) const
{
    if (!m_window || !m_decoration || m_progress < 1.0 || !m_item) {
        return false;
    }
    // The decoration's title rectangle is the painted bar: a title tab
    // (ADR-0264) leaves the strip beside it to the client.
    const QPointF local = decorationPosition(position);
    return m_decoration->titleBar().contains(local) && inputOwnerAt(position) == m_window;
}

QPointF KWinWindowTitleOverlay::decorationPosition(const QPointF &global) const
{
    return global - m_window->pos() - QPointF(0.0, m_bandOffset);
}

void KWinWindowTitleOverlay::setHovered(bool hovered)
{
    if (m_hovered == hovered) {
        return;
    }
    m_hovered = hovered;
    if (!hovered && m_decoration) {
        QHoverEvent leave(QEvent::HoverLeave, QPointF(), QPointF(), QPointF());
        QCoreApplication::sendEvent(m_decoration, &leave);
    }
}

void KWinWindowTitleOverlay::setPressedButtons(Qt::MouseButtons buttons)
{
    const bool wasHeld = held();
    m_pressedButtons = buttons;
    if (held() != wasHeld) {
        Q_EMIT heldChanged(held());
    }
}

bool KWinWindowTitleOverlay::stale() const
{
    return m_window && (!m_decoration || m_window->decoration() != m_decoration);
}

void KWinWindowTitleOverlay::releaseLostPress()
{
    if (!held()) {
        return;
    }
    const bool left = m_pressedButtons.testFlag(Qt::LeftButton);
    setPressedButtons(Qt::NoButton);
    if (left && m_window && !m_window->isDeleted() && !movedByKWin(m_window)) {
        m_window->processDecorationButtonRelease(Qt::LeftButton);
    }
}

void KWinWindowTitleOverlay::pointerAt(const QPointF &position)
{
    if (m_hovered && !held() && !ownsPointerAt(position)) {
        setHovered(false);
    }
    // KWin's move/resize filter swallows the release that ends a title drag,
    // so a press this class forwarded is over once KWin runs the move itself.
    if (held() && m_window && movedByKWin(m_window)) {
        setPressedButtons(Qt::NoButton);
    }
}

// AGENT-NOTE: the three handlers below mirror KWin's DecorationEventFilter
// (input.cpp), which never runs for this bar because a decoration without
// borders owns no input region. Positions sent to the decoration are relative
// to the painted bar; positions given to KWin's own title handling are
// relative to the frame, which is what its move offset is measured from.
bool KWinWindowTitleOverlay::pointerMotion(KWin::PointerMotionEvent *event)
{
    if (!event || !m_window || !m_decoration) {
        return false;
    }
    if (held() && event->buttons == Qt::NoButton) {
        // The release went elsewhere (a grab, a finished native move).
        setPressedButtons(Qt::NoButton);
    }
    // AGENT-GUARD: a button held since a press elsewhere is a drag the
    // client (a text selection, a drag-and-drop) or another router owns.
    // Taking its motion here would stall that drag over the bar.
    if (!held() && (event->buttons != Qt::NoButton || !ownsPointerAt(event->position))) {
        setHovered(false);
        return false;
    }
    m_hovered = true;
    const QPointF local = decorationPosition(event->position);
    QHoverEvent hover(QEvent::HoverMove, local, event->position, local);
    QCoreApplication::sendEvent(m_decoration, &hover);
    m_window->processDecorationMove(event->position - m_window->pos(), event->position);
    return true;
}

bool KWinWindowTitleOverlay::pointerButton(KWin::PointerButtonEvent *event)
{
    if (!event || !m_window || !m_decoration) {
        return false;
    }
    const bool pressed = event->state == KWin::PointerButtonState::Pressed;
    if (pressed ? !ownsPointerAt(event->position)
                : !m_pressedButtons.testFlag(event->button)) {
        return false;
    }
    const QPointer<KWin::Window> window = m_window;
    const QPointer<KDecoration3::Decoration> decoration = m_decoration;
    const QPointF local = decorationPosition(event->position);
    const QPointF frameLocal = event->position - window->pos();
    QMouseEvent mouse(pressed ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease,
                      local, event->position, event->button, event->buttons,
                      event->modifiers);
    mouse.setTimestamp(static_cast<quint64>(
        std::chrono::duration_cast<std::chrono::milliseconds>(event->timestamp).count()));
    mouse.setAccepted(false);
    QCoreApplication::sendEvent(decoration, &mouse);
    // AGENT-GUARD: a button (close) or the title double-click can close or
    // restore the window inside sendEvent(), which hides this overlay.
    if (!window || window->isDeleted()) {
        return true;
    }
    if (pressed) {
        setPressedButtons(m_pressedButtons | event->button);
        if (!mouse.isAccepted()) {
            window->processDecorationButtonPress(frameLocal, event->position, event->button);
        }
    } else {
        setPressedButtons(m_pressedButtons & ~Qt::MouseButtons(event->button));
        window->processDecorationButtonRelease(event->button);
    }
    return true;
}

bool KWinWindowTitleOverlay::pointerAxis(KWin::PointerAxisEvent *event)
{
    if (!event || (event->buttons != Qt::NoButton && !held())
        || !ownsPointerAt(event->position)) {
        return false;
    }
    const QPointF local = decorationPosition(event->position);
    const QPoint angle = event->orientation == Qt::Horizontal
        ? QPoint(qRound(event->delta), 0) : QPoint(0, qRound(event->delta));
    QWheelEvent wheel(local, event->position, QPoint(), angle, event->buttons,
                      event->modifiers, Qt::NoScrollPhase, false);
    wheel.setAccepted(false);
    QCoreApplication::sendEvent(m_decoration, &wheel);
    // Consumed either way: a wheel over the bar never scrolls the client
    // underneath it.
    return true;
}

QJsonObject KWinWindowTitleOverlay::diagnostics() const
{
    qsizetype sampled = 0;
    qsizetype inked = 0;
    if (!m_image.isNull()) {
        const int rows = std::min(m_image.height(),
                                  qCeil(m_titleHeight * m_image.devicePixelRatio()));
        for (int y = 0; y < rows; y += 2) {
            const auto *line = reinterpret_cast<const QRgb *>(m_image.constScanLine(y));
            for (int x = 0; x < m_image.width(); x += 4) {
                ++sampled;
                inked += qAlpha(line[x]) != 0 ? 1 : 0;
            }
        }
    }
    return {{QStringLiteral("sceneItemVisible"), m_item && m_item->isVisible()},
            {QStringLiteral("imageWidth"), m_image.width()},
            {QStringLiteral("imageHeight"), m_image.height()},
            {QStringLiteral("titleHeight"), m_titleHeight},
            {QStringLiteral("paintedInkFraction"),
             sampled > 0 ? double(inked) / double(sampled) : 0.0}};
}

void KWinWindowTitleOverlay::scheduleRender()
{
    if (m_renderScheduled || !m_window) {
        return;
    }
    m_renderScheduled = true;
    // Hover and press repaint several buttons in one turn; paint once.
    QTimer::singleShot(0, this, [this] {
        m_renderScheduled = false;
        render();
        updateItem();
    });
}

void KWinWindowTitleOverlay::render()
{
    if (!m_window || !m_decoration || m_window->isDeleted()) {
        return;
    }
    const qreal height = hiddenTitleHeight(m_window);
    if (height <= 0.0) {
        return;
    }
    m_titleHeight = height;
    const qreal ratio = m_window->output() ? m_window->output()->scale() : 1.0;
    const QSizeF logical(m_decoration->size().width(), m_titleHeight + ShadowRows);
    const QSize physical(qMax(1, qCeil(logical.width() * ratio)),
                         qMax(1, qCeil(logical.height() * ratio)));
    QImage image(physical, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(ratio);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF bar(0.0, 0.0, logical.width(), m_titleHeight);
        painter.save();
        painter.setClipRect(bar);
        m_decoration->paint(&painter, bar);
        painter.restore();
        // The shadow follows the painted bar, which a title tab makes
        // narrower than the window.
        const QRectF title = m_decoration->titleBar();
        const qreal shadowWidth = title.isValid() ? title.width() : logical.width();
        QLinearGradient shadow(0.0, m_titleHeight, 0.0, m_titleHeight + ShadowRows);
        shadow.setColorAt(0.0, QColor(0, 0, 0, 70));
        shadow.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.fillRect(QRectF(0.0, m_titleHeight, shadowWidth, ShadowRows), shadow);
    }
    m_image = image;
}

void KWinWindowTitleOverlay::updateItem()
{
    if (!m_item) {
        return;
    }
    const bool renderable = m_window && !m_window->isDeleted() && !m_image.isNull()
        && m_progress > 0.0;
    m_item->setVisible(renderable);
    if (!renderable) {
        return;
    }
    // The bar slides out from under its top edge: the rows not yet dropped
    // are cropped away rather than painted above the window, where a panel,
    // another output or nothing at all lies.
    const qreal ratio = m_image.devicePixelRatio();
    const qreal fullHeight = m_titleHeight + ShadowRows;
    const qreal cropped = m_titleHeight * (1.0 - m_progress);
    const int cropRows = std::clamp(qRound(cropped * ratio), 0, m_image.height() - 1);
    if (m_image.cacheKey() != m_pushedKey || cropRows != m_pushedCrop) {
        m_item->setImage(cropRows > 0
                             ? m_image.copy(0, cropRows, m_image.width(),
                                            m_image.height() - cropRows)
                             : m_image);
        m_pushedKey = m_image.cacheKey();
        m_pushedCrop = cropRows;
    }
    m_item->setPosition(QPointF(0.0, m_bandOffset));
    m_item->setSize(QSizeF(m_image.width() / ratio, fullHeight - cropped));
}

} // namespace QindaQt::Compositor::KWinIntegration

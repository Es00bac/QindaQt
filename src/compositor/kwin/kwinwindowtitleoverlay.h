// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "titleoverlayinput.h"

#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QRectF>

#include <memory>

namespace KDecoration3 {
class Decoration;
}
namespace KWin {
class ImageItem;
class Window;
}

namespace QindaQt::Compositor::KWinIntegration {

// Presents one maximized window's auto-hidden title bar (ADR-0463): paints
// the window's own decoration into a scene image laid over the client's top
// rows, and forwards the bar's mouse input to that decoration and to KWin's
// title-bar handling, the way KWin's decoration filter does for a bar that
// owns real border rows.
//
// AGENT-CONTRACT: the other side is QindaDecoration. In auto-hide mode it
// reserves no border, publishes the bar's height as the dynamic property
// qindaqtTitleOverlayHeight, still lays out and paints a full title bar in
// its top rows when paint() is called, and exposes a title rectangle only
// while this class holds qindaqtTitleOverlayRevealed true. A foreign
// decoration never sets the height property and is never presented.
//
// Owns at most one scene item, a child of the window's WindowItem. GUI
// thread only. The owner must call releaseSceneItems() before KWin tears the
// scene down, and hide() when the window stops qualifying.
class KWinWindowTitleOverlay final : public QObject, public TitleOverlayInput
{
    Q_OBJECT

public:
    explicit KWinWindowTitleOverlay(QObject *parent = nullptr);
    ~KWinWindowTitleOverlay() override;

    // The height of `window`'s auto-hidden title bar in logical pixels, or 0
    // when it has none (not maximized, another decoration, option off).
    [[nodiscard]] static qreal hiddenTitleHeight(const KWin::Window *window);
    // The topmost window that would receive pointer input at `position`.
    [[nodiscard]] static KWin::Window *inputOwnerAt(const QPointF &position);

    // Starts presenting `window`'s bar `bandOffset` logical pixels below the
    // top of its frame (non-zero when a panel covers the frame's first rows).
    // Replaces any window presented before. False when nothing can be shown.
    [[nodiscard]] bool show(KWin::Window *window, qreal bandOffset);
    // 0 hidden .. 1 fully dropped; the bar slides out from its top edge.
    void setProgress(qreal progress);
    // Moves the bar lower when a panel appeared over it; never back up while
    // shown, so the bar cannot slip out from under the pointer.
    void raiseBandOffset(qreal bandOffset);
    void hide();
    void releaseSceneItems() noexcept;

    // Out of line: KWin::Window is only forward-declared here.
    [[nodiscard]] KWin::Window *window() const;
    [[nodiscard]] qreal bandOffset() const noexcept { return m_bandOffset; }
    // The global rectangle of the fully dropped bar.
    [[nodiscard]] QRectF band() const;
    // A press that began on the bar is still down.
    [[nodiscard]] bool held() const noexcept { return m_pressedButtons != Qt::NoButton; }
    // The pointer is at `position` whether or not a filter delivered the
    // motion (a popup grab swallows it): ends hover once it left the bar.
    void pointerAt(const QPointF &position);
    // The presented window replaced its decoration; the image and the
    // forwarded input belong to one that no longer exists.
    [[nodiscard]] bool stale() const;
    // Every button is up, yet a press this class forwarded was never
    // released through it (a popup grab swallowed the release).
    void releaseLostPress();
    // Diagnostics only: whether the scene item is visible and how much of the
    // bar's rows the decoration actually painted (`paintedInkFraction`, the
    // share of sampled pixels that are not transparent). A nested row reads
    // this where it cannot capture pixels.
    [[nodiscard]] QJsonObject diagnostics() const;

    [[nodiscard]] bool pointerMotion(KWin::PointerMotionEvent *event) override;
    [[nodiscard]] bool pointerButton(KWin::PointerButtonEvent *event) override;
    [[nodiscard]] bool pointerAxis(KWin::PointerAxisEvent *event) override;

Q_SIGNALS:
    // held() changed.
    void heldChanged(bool held);
    // The presented window closed, changed decoration or lost its hidden
    // bar; the owner should re-evaluate and usually hide().
    void invalidated();

private:
    [[nodiscard]] bool ownsPointerAt(const QPointF &position) const;
    [[nodiscard]] QPointF decorationPosition(const QPointF &global) const;
    void setHovered(bool hovered);
    void setPressedButtons(Qt::MouseButtons buttons);
    void scheduleRender();
    void render();
    void updateItem();
    void dropItem() noexcept;

    QPointer<KWin::Window> m_window;
    QPointer<KDecoration3::Decoration> m_decoration;
    std::unique_ptr<KWin::ImageItem> m_item;
    QImage m_image;
    qint64 m_pushedKey = 0;
    int m_pushedCrop = -1;
    qreal m_titleHeight = 0.0;
    qreal m_bandOffset = 0.0;
    qreal m_progress = 0.0;
    Qt::MouseButtons m_pressedButtons;
    bool m_hovered = false;
    bool m_renderScheduled = false;
};

} // namespace QindaQt::Compositor::KWinIntegration

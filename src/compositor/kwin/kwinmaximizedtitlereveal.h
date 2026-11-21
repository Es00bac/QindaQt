// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "titlerevealpolicy.h"

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QTimer>

#include <memory>
#include <optional>

namespace KWin {
class Window;
}

namespace QindaQt::Compositor::KWinIntegration {

class KWinChromeManager;
class KWinWindowTitleOverlay;
class ManagedWindowRegistry;
class TitleOverlayInput;

// Drops an auto-hidden maximized title bar down over the content while the
// pointer is at the top of the screen, and puts it away again (ADR-0463).
// One coordinator serves both chrome sets:
//
//   - an independent window: KWinWindowTitleOverlay paints the window's own
//     decoration and forwards its input;
//   - a container: KWinChromeManager is told how far the shared title row
//     has dropped, which moves both its painting and its hit testing.
//
// It watches the pointer through a KWin input spy, so it sees motion that a
// filter consumed (a native move, a dock drag) and never consumes anything
// itself. TitleRevealPolicy decides when; this class finds the candidate
// under the pointer, runs the slide and keeps at most one bar presented.
//
// `registry` and `chrome` are borrowed and must outlive this object. GUI
// thread only.
class KWinMaximizedTitleReveal final : public QObject
{
    Q_OBJECT

public:
    KWinMaximizedTitleReveal(ManagedWindowRegistry &registry, KWinChromeManager &chrome,
                             QObject *parent = nullptr);
    ~KWinMaximizedTitleReveal() override;

    // The mouse input of a dropped window title bar; hand it to the
    // interaction filter. Valid for this object's lifetime.
    [[nodiscard]] TitleOverlayInput *windowInput() const;
    // Slide duration in milliseconds; 0 (reduced motion) shows and hides the
    // bar at once.
    void setMotionDuration(int milliseconds);
    // Whether any container can have a hidden row at all. While false the
    // pointer path never looks a window's container up: that lookup builds a
    // window id per stacked window on every motion event near the top edge.
    void setContainersAutoHide(bool enabled) noexcept { m_containersAutoHide = enabled; }
    // Whether windows can have a hidden bar. With both options off the
    // pointer path does nothing at all once no bar is presented.
    void setWindowsAutoHide(bool enabled) noexcept { m_windowsAutoHide = enabled; }
    // Must run before KWin tears the scene down (the bar image is a child of
    // a WindowItem). Whatever was presented is put away.
    void releaseSceneItems() noexcept;
    // Puts every bar away without animation: session shutdown, a preference
    // change, compositing off.
    void dismiss();
    // Diagnostics only (Compositor1 Capabilities, `hybrid.titleReveal`): what
    // is presented, how far it has dropped, where, and whether its scene
    // image is visible. Empty `kind` means nothing is presented.
    [[nodiscard]] QJsonObject diagnostics() const;

public Q_SLOTS:
    // Re-checks the presented bar against the live state (plans republished,
    // a window unmaximized or closed, an output changed) and puts it away
    // when it no longer applies.
    void revalidate();

private:
    class Spy;

    void pointerMoved(const QPointF &position, Qt::MouseButtons buttons);
    void pointerPressed(const QPointF &position);
    void pointerReleased(Qt::MouseButtons buttons);
    [[nodiscard]] std::optional<TitleRevealCandidate> candidateAt(const QPointF &position) const;
    [[nodiscard]] std::optional<TitleRevealCandidate> candidateFor(
        KWin::Window *window, const QRectF &output) const;
    [[nodiscard]] std::optional<TitleRevealCandidate> refreshed(
        const TitleRevealCandidate &candidate) const;
    void arm(int delayMs);
    void expire();
    void synchronize();
    void present(const TitleRevealCandidate &candidate);
    void startSlide(qreal goal);
    void advanceSlide();
    void applyProgress();
    void dropPresentation();
    [[nodiscard]] qint64 now() const { return m_clock.elapsed(); }

    ManagedWindowRegistry &m_registry;
    KWinChromeManager &m_chrome;
    std::unique_ptr<KWinWindowTitleOverlay> m_windowOverlay;
    std::unique_ptr<Spy> m_spy;
    TitleRevealPolicy m_policy;
    QElapsedTimer m_clock;
    QTimer m_deadline;
    QTimer m_slide;
    QElapsedTimer m_slideClock;
    // What is on screen (possibly sliding away): may lag the policy.
    std::optional<TitleRevealCandidate> m_presented;
    QPointF m_pointer;
    qreal m_progress = 0.0;
    qreal m_slideFrom = 0.0;
    qreal m_slideGoal = 0.0;
    int m_motionMs = 130;
    bool m_containersAutoHide = false;
    bool m_windowsAutoHide = false;
};

} // namespace QindaQt::Compositor::KWinIntegration

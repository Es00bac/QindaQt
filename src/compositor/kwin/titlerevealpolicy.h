// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>

#include <optional>

namespace QindaQt::Compositor::KWinIntegration {

// One maximized window or container whose title bar is auto-hidden
// (ADR-0463), described by the two rectangles the pointer deals with.
struct TitleRevealCandidate final
{
    enum class Kind : quint8 {
        Window,
        Container,
    };

    Kind kind = Kind::Window;
    // A managed window id or a container id, by `kind`.
    QString id;
    // Where the pointer asks for the bar: from the top of the output down
    // through the first rows of the place the bar drops into. With a panel
    // above the window that is the panel; without one, the screen edge.
    QRectF triggerZone;
    // Where the dropped bar is painted and takes input.
    QRectF band;

    [[nodiscard]] bool sameTarget(const TitleRevealCandidate &other) const
    {
        return kind == other.kind && id == other.id;
    }
    friend bool operator==(const TitleRevealCandidate &, const TitleRevealCandidate &) = default;
};

// Decides when an auto-hidden title bar is shown. Pure: the caller supplies
// pointer positions, the candidate under the pointer and a monotonic clock,
// and arms a timer for the delay each call returns.
//
//   Hidden --pointer rests in a trigger zone for dwell--> Shown
//   Shown --pointer leaves zone and bar--> Lingering --linger--> Hidden
//
// The dwell keeps a pointer that merely crosses the top of the screen from
// dropping a bar over the application's own top row; the linger lets the
// pointer travel from the trigger zone down onto the bar and wander a little.
class TitleRevealPolicy final
{
public:
    struct Timing final
    {
        int dwellMs = 140;
        int lingerMs = 320;
        // Rows below the bar that still count as "on the bar".
        qreal slack = 6.0;
    };

    enum class Phase : quint8 {
        Hidden,
        Arming,
        Shown,
        Lingering,
    };

    // No timer is needed.
    static constexpr int NoDeadline = -1;

    TitleRevealPolicy();
    explicit TitleRevealPolicy(Timing timing);

    // The pointer is at `position`. `candidate` is the hidden bar whose
    // trigger zone holds it, if any; it is consulted only while nothing is
    // shown. Returns the milliseconds after which expire() must run, or
    // NoDeadline.
    [[nodiscard]] int pointerMoved(const QPointF &position,
                                   const std::optional<TitleRevealCandidate> &candidate,
                                   qint64 nowMs);
    // A press away from the shown bar and its trigger zone dismisses the bar
    // at once: the user has gone back to the application.
    void pointerPressed(const QPointF &position);
    // While held (a press that began on the bar is still down, or its menu is
    // open) the bar stays whatever the pointer does.
    void setHeld(bool held, qint64 nowMs);
    [[nodiscard]] int expire(qint64 nowMs);
    // Replaces the shown bar's rectangles (a panel slid, the output changed).
    // Ignored unless `candidate` is the shown target.
    void updateShown(const TitleRevealCandidate &candidate);
    void reset();

    [[nodiscard]] Phase phase() const noexcept { return m_phase; }
    // The bar that is shown or lingering; empty while hidden or arming.
    [[nodiscard]] std::optional<TitleRevealCandidate> shown() const;

private:
    [[nodiscard]] bool onShownTarget(const QPointF &position) const;
    [[nodiscard]] int remaining(qint64 nowMs) const;

    Timing m_timing;
    Phase m_phase = Phase::Hidden;
    TitleRevealCandidate m_target;
    QPointF m_lastPosition;
    qint64 m_deadlineMs = 0;
    bool m_held = false;
};

} // namespace QindaQt::Compositor::KWinIntegration

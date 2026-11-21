// SPDX-License-Identifier: GPL-3.0-or-later
#include "titlerevealpolicy.h"

#include <algorithm>
#include <utility>

namespace QindaQt::Compositor::KWinIntegration {

TitleRevealPolicy::TitleRevealPolicy() = default;

TitleRevealPolicy::TitleRevealPolicy(Timing timing)
    : m_timing(timing)
{
}

bool TitleRevealPolicy::onShownTarget(const QPointF &position) const
{
    return m_target.triggerZone.contains(position)
        || m_target.band.adjusted(0.0, 0.0, 0.0, m_timing.slack).contains(position);
}

int TitleRevealPolicy::remaining(qint64 nowMs) const
{
    return static_cast<int>(std::max<qint64>(0, m_deadlineMs - nowMs));
}

int TitleRevealPolicy::pointerMoved(const QPointF &position,
                                    const std::optional<TitleRevealCandidate> &candidate,
                                    qint64 nowMs)
{
    m_lastPosition = position;
    if (m_phase == Phase::Shown || m_phase == Phase::Lingering) {
        if (m_held || onShownTarget(position)) {
            m_phase = Phase::Shown;
            return NoDeadline;
        }
        if (m_phase == Phase::Shown) {
            m_phase = Phase::Lingering;
            m_deadlineMs = nowMs + m_timing.lingerMs;
        }
        return remaining(nowMs);
    }
    if (!candidate) {
        reset();
        return NoDeadline;
    }
    if (m_phase == Phase::Arming && m_target.sameTarget(*candidate)) {
        // Still resting on the same bar: the dwell keeps running.
        m_target = *candidate;
        return remaining(nowMs);
    }
    m_phase = Phase::Arming;
    m_target = *candidate;
    m_deadlineMs = nowMs + m_timing.dwellMs;
    return remaining(nowMs);
}

void TitleRevealPolicy::pointerPressed(const QPointF &position)
{
    m_lastPosition = position;
    if ((m_phase == Phase::Shown || m_phase == Phase::Lingering) && !m_held
        && !onShownTarget(position)) {
        reset();
    }
}

void TitleRevealPolicy::setHeld(bool held, qint64 nowMs)
{
    if (m_held == held) {
        return;
    }
    m_held = held;
    if (m_phase != Phase::Shown && m_phase != Phase::Lingering) {
        return;
    }
    if (held) {
        m_phase = Phase::Shown;
    } else if (!onShownTarget(m_lastPosition)) {
        // The press ended away from the bar; give it the usual linger.
        m_phase = Phase::Lingering;
        m_deadlineMs = nowMs + m_timing.lingerMs;
    }
}

int TitleRevealPolicy::expire(qint64 nowMs)
{
    if (m_phase == Phase::Arming) {
        if (nowMs < m_deadlineMs) {
            return remaining(nowMs);
        }
        m_phase = Phase::Shown;
        return NoDeadline;
    }
    if (m_phase == Phase::Lingering) {
        if (nowMs < m_deadlineMs) {
            return remaining(nowMs);
        }
        reset();
    }
    return NoDeadline;
}

void TitleRevealPolicy::updateShown(const TitleRevealCandidate &candidate)
{
    if ((m_phase == Phase::Shown || m_phase == Phase::Lingering)
        && m_target.sameTarget(candidate)) {
        m_target = candidate;
    }
}

void TitleRevealPolicy::reset()
{
    m_phase = Phase::Hidden;
    m_target = {};
    m_held = false;
}

std::optional<TitleRevealCandidate> TitleRevealPolicy::shown() const
{
    if (m_phase == Phase::Shown || m_phase == Phase::Lingering) {
        return m_target;
    }
    return std::nullopt;
}

} // namespace QindaQt::Compositor::KWinIntegration

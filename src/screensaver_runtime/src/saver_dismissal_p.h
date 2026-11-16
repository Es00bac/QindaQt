// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QPointF>
#include <QtGlobal>
#include <optional>
namespace QindaQt::Screensaver::Detail {
// Decides whether one input event ends a running saver. Pure policy: the
// caller supplies the time since the saver's first presented frame (negative
// while nothing has been presented) and the event facts; no clock, no event
// loop, no quit. One instance per saver process. GUI thread only.
//
// AGENT-GUARD: the grace is measured from the first presented frame, never
// from process start. The Lantern drew its first frame 2.5 s after launch on
// qinda (2026-11-16), so a grace counted from launch had already run out when
// the saver appeared, the first pointer event closed it, and Settings saw a
// clean exit: "Preview does nothing". Motion also needs real travel from the
// first position seen after the grace; a resting hand or sensor jitter is not
// the user returning.
class SaverDismissal final {
public:
  enum class Input { Key, Press, Motion };
  static constexpr qint64 GraceMilliseconds = 800;
  // Manhattan distance in logical pixels, the same order as xscreensaver's
  // pointer hysteresis.
  static constexpr qreal MotionHysteresis = 12.0;

  [[nodiscard]] bool dismisses(Input input, qint64 sinceShownMilliseconds,
                               QPointF globalPosition = {});

private:
  std::optional<QPointF> m_motionAnchor;
};
} // namespace QindaQt::Screensaver::Detail

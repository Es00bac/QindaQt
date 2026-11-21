// SPDX-License-Identifier: LGPL-3.0-or-later
#include "saver_dismissal_p.h"
namespace QindaQt::Screensaver::Detail {
bool SaverDismissal::dismisses(const Input input, const qint64 sinceShownMilliseconds,
                               const QPointF globalPosition) {
  // A key press is deliberate, and a window that is not yet shown cannot have
  // keyboard focus, so it needs no grace.
  if (input == Input::Key) return true;
  if (sinceShownMilliseconds < GraceMilliseconds) return false;
  if (input == Input::Press) return true;
  if (!m_motionAnchor) {
    m_motionAnchor = globalPosition;
    return false;
  }
  return (globalPosition - *m_motionAnchor).manhattanLength() > MotionHysteresis;
}
} // namespace QindaQt::Screensaver::Detail

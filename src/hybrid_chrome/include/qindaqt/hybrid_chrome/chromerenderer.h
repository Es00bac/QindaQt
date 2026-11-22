// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "chrometypes.h"

class QPainter;

namespace QindaQt::HybridChrome {

// Where the shared title row is shown.
enum class ChromeTitleRowPlacement : quint8 {
    // On top of the container frame, joined to the body below it.
    Attached,
    // Dropped down from the top edge of an output over a maximized
    // container's content while its title row is auto-hidden (ADR-0463).
    // ADR-0464: the row is the attached row turned upside down. Its outline
    // is flipped so the edge it hangs from faces the top of the screen, a
    // split-deck row's two pieces hang from a rail along the top instead of
    // standing on the body's top edge, and nothing is painted below the row
    // (no body edge across the gap, no member focus cue, no dividers).
    DroppedFromTop,
};

class ChromeRenderer final
{
public:
    // The caller owns an active painter. Rendering reads only the plan/state
    // and never mutates compositor or client-window state.
    static void paint(QPainter &painter,
                      const ChromeRenderPlan &plan,
                      const ChromePaintState &state = {});
    // The same plan with its title row shown at `placement`. For
    // DroppedFromTop only the rows from the outer frame top through the title
    // row bottom are painted; the painter's pixels below them are untouched.
    //
    // AGENT-NOTE: an overload rather than a defaulted parameter keeps the
    // three-argument symbol for already-built consumers of this library.
    static void paint(QPainter &painter,
                      const ChromeRenderPlan &plan,
                      const ChromePaintState &state,
                      ChromeTitleRowPlacement placement);
};

} // namespace QindaQt::HybridChrome

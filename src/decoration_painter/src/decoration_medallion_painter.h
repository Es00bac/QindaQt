// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_button_style.h"

// Private to the decoration painter: the medallions button style (Urushi
// Lacquer Inlay, ADR-0465). Recessed circular lacquer bezel wells with a fine
// metallic rim, luminous enamel action core, and crisp centered glyph.
// AGENT-CONTRACT: paintStyledButton routes DecorationButtonFill::Medallion
// here before generic plate paths, keeping all pixel-pinned styles unchanged.
namespace QindaQt::Decoration {

void paintMedallionButton(QPainter &painter, const DecorationButtonStyle &style,
                          const DecorationChrome &chrome, const DecorationStyledButton &button);

} // namespace QindaQt::Decoration

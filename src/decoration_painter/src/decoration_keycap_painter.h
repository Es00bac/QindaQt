// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_button_style.h"

// Private to the decoration painter: the keycaps button style (Qind Qompany
// "workshop issue") and the glyph dispatch it shares with the generic button
// painter in decoration_button_painter.cpp.
// AGENT-CONTRACT: paintStyledButton routes DecorationButtonFill::Keycap here
// before any other plate work, so the pixel-pinned Tint/Classic, Plate/Lines
// and Halo/Console paths never see a keycap. paintStyledGlyph is defined in
// decoration_button_painter.cpp (it owns the glyph families).
namespace QindaQt::Decoration {

// Draws `style.glyphs` for `button` in `ink`, centred on `inset` (Classic and
// Console) or on button.geometry (Lines).
void paintStyledGlyph(QPainter &painter, const DecorationButtonStyle &style,
                      const DecorationStyledButton &button, const QRectF &inset,
                      const QColor &ink);

// A bone key with a 1 px rim and 2 px skirt in the darker shade, a navy
// legend, hover face in the action colour, a pressed sink of 1 px and 55
// percent opacity when inactive. The caller has turned antialiasing on.
void paintKeycapButton(QPainter &painter, const DecorationButtonStyle &style,
                       const DecorationChrome &chrome, const DecorationStyledButton &button);

} // namespace QindaQt::Decoration

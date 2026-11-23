// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_button_style.h"

// Private to the decoration painter: the Bauhaus Stamps button style (Kinetica,
// ADR-0466). Tactile inked square-lozenge stamps with solid hard-edge diagonal
// offset shadows that physically compress when pressed, vivid semantic color
// fills on active windows, and quiet wireframe draft outlines when inactive.
namespace QindaQt::Decoration {

void paintStampButton(QPainter &painter, const DecorationButtonStyle &style,
                      const DecorationChrome &chrome, const DecorationStyledButton &button);

} // namespace QindaQt::Decoration

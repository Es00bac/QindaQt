// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace KWin {
struct PointerAxisEvent;
struct PointerButtonEvent;
struct PointerMotionEvent;
}

namespace QindaQt::Compositor::KWinIntegration {

// Mouse input for a title bar the compositor paints over a maximized window
// (ADR-0463). KWinInteractionFilter offers it every mouse event that no
// QindaQt router claimed, before native KDecoration and the client see it.
// Each method returns true to consume the event. Implementations are borrowed
// and must outlive the filter or be withdrawn first.
class TitleOverlayInput
{
public:
    virtual ~TitleOverlayInput() = default;
    [[nodiscard]] virtual bool pointerMotion(KWin::PointerMotionEvent *event) = 0;
    [[nodiscard]] virtual bool pointerButton(KWin::PointerButtonEvent *event) = 0;
    [[nodiscard]] virtual bool pointerAxis(KWin::PointerAxisEvent *event) = 0;
};

} // namespace QindaQt::Compositor::KWinIntegration

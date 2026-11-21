// SPDX-License-Identifier: GPL-3.0-or-later
#include "kwininteractionfilter.h"

#include "hybridchromepointerrouter.h"
#include "hybridiconchiprouter.h"
#include "minimizedgatherpager.h"
#include "titleoverlayinput.h"

#include "qindaqt/hybrid_input/containerchords.h"

#include <core/inputdevice.h>
#include <input.h>
#include <input_event.h>
#include <inputmethod.h>
#include <main.h>
#include <tablet_input.h>
#include <window.h>
#include <workspace.h>

#include <utility>

namespace QindaQt::Compositor::KWinIntegration {

class KWinInteractionFilter::Filter final : public KWin::InputEventFilter
{
public:
    explicit Filter(KWinInteractionFilter &owner)
        : KWin::InputEventFilter(KWin::InputFilterOrder::Decoration)
        , m_owner(owner)
    {
    }

    bool pointerMotion(KWin::PointerMotionEvent *event) override
    {
        return m_owner.pointerMotion(event);
    }

    bool pointerButton(KWin::PointerButtonEvent *event) override
    {
        return m_owner.pointerButton(event);
    }

    bool pointerAxis(KWin::PointerAxisEvent *event) override
    {
        return m_owner.pointerAxis(event);
    }

    bool keyboardKey(KWin::KeyboardKeyEvent *event) override
    {
        return m_owner.keyboardKey(event);
    }

    bool touchDown(KWin::TouchDownEvent *event) override
    {
        return m_owner.touchDown(event);
    }

    bool touchMotion(KWin::TouchMotionEvent *event) override
    {
        return m_owner.touchMotion(event);
    }

    bool touchUp(KWin::TouchUpEvent *event) override
    {
        return m_owner.touchUp(event);
    }

    bool touchCancel() override
    {
        return m_owner.touchCancel();
    }

    bool tabletToolProximityEvent(KWin::TabletToolProximityEvent *event) override
    {
        return m_owner.tabletToolProximity(event);
    }

    bool tabletToolAxisEvent(KWin::TabletToolAxisEvent *event) override
    {
        return m_owner.tabletToolAxis(event);
    }

    bool tabletToolTipEvent(KWin::TabletToolTipEvent *event) override
    {
        return m_owner.tabletToolTip(event);
    }

    bool tabletToolButtonEvent(KWin::TabletToolButtonEvent *event) override
    {
        return m_owner.tabletToolButton(event);
    }

private:
    KWinInteractionFilter &m_owner;
};

// ADR-0085. Installed at GlobalShortcut order - strictly before
// InteractiveMoveResize (KWin's own MoveResizeFilter) and therefore before
// this class's own `Filter` above, which sits at Decoration order. Watches
// only for the late-Shift-mid-native-move takeover; every other event it
// sees passes through unconsumed so KWin's own move continues exactly as
// today whenever the takeover chord never completes.
class KWinInteractionFilter::EarlyTakeoverFilter final : public KWin::InputEventFilter
{
public:
    explicit EarlyTakeoverFilter(KWinInteractionFilter &owner)
        : KWin::InputEventFilter(KWin::InputFilterOrder::GlobalShortcut)
        , m_owner(owner)
    {
    }

    bool pointerMotion(KWin::PointerMotionEvent *event) override
    {
        return m_owner.earlyPointerMotion(event);
    }

    bool pointerButton(KWin::PointerButtonEvent *event) override
    {
        return m_owner.earlyPointerButton(event);
    }

    bool keyboardKey(KWin::KeyboardKeyEvent *event) override
    {
        return m_owner.earlyKeyboardKey(event);
    }

    // ADR-0282: modifier + wheel roll-up must be judged here, before KWin's
    // GlobalShortcut filter hands Meta+wheel to an axis shortcut (zoom) and
    // before the Decoration-order chrome router scrolls a tab strip.
    bool pointerAxis(KWin::PointerAxisEvent *event) override
    {
        return m_owner.earlyPointerAxis(event);
    }

private:
    KWinInteractionFilter &m_owner;
};

KWinInteractionFilter::KWinInteractionFilter(KWin::InputRedirection *input,
                                             HybridInput::InteractionController &controller,
                                             IntentSink sink,
                                             HybridChromePointerRouter *chromeRouter,
                                             ChromeDecisionSink chromeSink,
                                             TakeoverSourceResolver takeoverSource)
    : m_input(input)
    , m_controller(controller)
    , m_sink(std::move(sink))
    , m_chromeRouter(chromeRouter)
    , m_chromeSink(std::move(chromeSink))
    , m_takeoverSource(std::move(takeoverSource))
    , m_lateShiftDetector(controller.pointerModifiers())
{
    if (!m_input) {
        return;
    }
    m_filter = std::make_unique<Filter>(*this);
    // AGENT-CONTRACT: Decoration order places this filter after KWin's Popup
    // filter and before native Decoration (lower_bound inserts equal weights
    // first). Thus an outside press dismisses a popup grab without also
    // activating/mutating Hybrid chrome, while shared/native decoration input
    // still reaches QindaQt before KWin begins its own titlebar operation.
    m_input->installInputEventFilter(m_filter.get());
    m_earlyFilter = std::make_unique<EarlyTakeoverFilter>(*this);
    m_input->installInputEventFilter(m_earlyFilter.get());
}

KWinInteractionFilter::~KWinInteractionFilter()
{
    // InputEventFilter's destructor unregisters itself. Destroy it while KWin
    // input and the controller/sink collaborators are still valid.
    m_earlyFilter.reset();
    m_filter.reset();
    m_input = nullptr;
}

bool KWinInteractionFilter::installed() const
{
    return m_filter != nullptr && m_earlyFilter != nullptr;
}

void KWinInteractionFilter::setIconifyHooks(IconifyInputHooks hooks)
{
    m_iconify = std::move(hooks);
}

void KWinInteractionFilter::setModifierChordHooks(ModifierChordHooks hooks)
{
    m_modifierChords = std::move(hooks);
}

bool KWinInteractionFilter::beginKeyboardDock(const HybridInput::HitTarget &source)
{
    if (m_chromeRouter && m_chromeRouter->active()) {
        return false;
    }
    return dispatch(m_controller.beginKeyboardDock(source));
}

bool KWinInteractionFilter::beginKeyboardMove(const HybridInput::HitTarget &source)
{
    if (m_chromeRouter && m_chromeRouter->active()) {
        return false;
    }
    return dispatch(m_controller.beginKeyboardMove(source));
}

bool KWinInteractionFilter::beginKeyboardDividerResize(
    const HybridInput::HitTarget &source)
{
    if (m_chromeRouter && m_chromeRouter->active()) {
        return false;
    }
    return dispatch(m_controller.beginKeyboardDividerResize(source));
}

bool KWinInteractionFilter::beginKeyboardContainerResize(
    const HybridInput::HitTarget &source)
{
    if (m_chromeRouter && m_chromeRouter->active()) {
        return false;
    }
    return dispatch(m_controller.beginKeyboardContainerResize(source));
}

void KWinInteractionFilter::cancelChrome()
{
    if (m_chromeRouter) {
        static_cast<void>(dispatchChrome(m_chromeRouter->cancel()));
    }
    if (m_iconify.chipRouter) {
        static_cast<void>(dispatchChip(m_iconify.chipRouter->cancel()));
    }
}

void KWinInteractionFilter::setDockingModifiers(std::optional<Qt::KeyboardModifiers> modifiers)
{
    m_controller.setPointerModifiers(modifiers);
    m_lateShiftDetector.setRequiredModifiers(modifiers);
    // ADR-0282: one setting moves every chord; the wheel uses the modifier
    // without Shift, like the move and resize chords.
    m_wheelRoll.setModifier(HybridInput::windowManagementModifier(modifiers));
}

void KWinInteractionFilter::invalidateChromeTargets()
{
    if (m_chromeRouter) {
        static_cast<void>(dispatchChrome(m_chromeRouter->invalidateTargets()));
    }
    if (m_iconify.chipRouter) {
        static_cast<void>(dispatchChip(m_iconify.chipRouter->invalidateTargets()));
    }
}

void KWinInteractionFilter::cancel()
{
    cancelChrome();
    static_cast<void>(dispatch(m_controller.cancel()));
}

bool KWinInteractionFilter::pointerOwnedByPenOrTouch() const
{
    // AGENT-GUARD: while a pen or finger drives a gesture, the mouse or
    // touchpad stays KWin's and the client's. Its motion carries no pressed
    // button, which the routers' lost-release rule reads as the gesture
    // ending, and its click would commit the pen's or finger's drag at the
    // mouse cursor. Each clause is bounded by a gesture that is visibly
    // running, so a lost lift cannot lock the mouse out of chrome.
    return m_tabletGesture || (m_titlePickup.pickedUp() && m_controller.active())
        || (m_touch.active() && m_chromeRouter && m_chromeRouter->active());
}

bool KWinInteractionFilter::pointerMotion(KWin::PointerMotionEvent *event)
{
    if (!event || pointerOwnedByPenOrTouch()) {
        return false;
    }
    if (routeMotion({
            .position = event->position,
            .changedButton = Qt::NoButton,
            .buttons = event->buttons,
            .modifiers = event->modifiers,
        })) {
        return true;
    }
    return m_titleOverlay && m_titleOverlay->pointerMotion(event);
}

bool KWinInteractionFilter::routeMotion(const HybridInput::PointerEvent &normalized)
{
    if (m_iconify.pagerRouter
        && m_iconify.pagerRouter->pointerMove(normalized.position)) {
        return true;
    }
    if (!m_controller.active() && m_chromeRouter
        && dispatchChrome(m_chromeRouter->pointerMove(normalized))) {
        return true;
    }
    if (!m_controller.active() && m_iconify.chipRouter
        && dispatchChip(m_iconify.chipRouter->pointerMove(normalized))) {
        return true;
    }
    return dispatch(m_controller.pointerMove(normalized));
}

bool KWinInteractionFilter::pointerButton(KWin::PointerButtonEvent *event)
{
    if (!event || pointerOwnedByPenOrTouch()) {
        return false;
    }
    if (routeButton({
            .position = event->position,
            .changedButton = event->button,
            .buttons = event->buttons,
            .modifiers = event->modifiers,
        }, event->state == KWin::PointerButtonState::Pressed)) {
        return true;
    }
    return m_titleOverlay && m_titleOverlay->pointerButton(event);
}

bool KWinInteractionFilter::routeButton(const HybridInput::PointerEvent &normalized,
                                        bool pressed)
{
    if (m_iconify.pagerRouter) {
        if (pressed && m_iconify.pagerRouter->pointerPress(
                           normalized.position,
                           normalized.changedButton == Qt::LeftButton)) {
            return true;
        }
        if (!pressed && m_iconify.pagerRouter->pointerActive()) {
            const auto hit = m_iconify.pagerRouter->pointerRelease(normalized.position);
            if (hit && m_iconify.pagerSink) {
                m_iconify.pagerSink(*hit);
            }
            return true;
        }
    }
    if (!m_controller.active() && m_chromeRouter) {
        const auto chromeDecision = pressed ? m_chromeRouter->pointerPress(normalized)
                                            : m_chromeRouter->pointerRelease(normalized);
        if (dispatchChrome(chromeDecision)) {
            return true;
        }
    }
    if (!m_controller.active() && m_iconify.chipRouter) {
        // Chips take the ordinary sequence after container chrome; a chip
        // stacked above chrome is denied to the chrome resolver instead.
        const auto chipDecision = pressed ? m_iconify.chipRouter->pointerPress(normalized)
                                          : m_iconify.chipRouter->pointerRelease(normalized);
        if (dispatchChip(chipDecision)) {
            return true;
        }
    }
    if (pressed) {
        const auto decision = m_controller.pointerPress(normalized);
        if (decision.consumed || !decision.intents.isEmpty()) {
            return dispatch(decision);
        }
        return modifierWindowResize(normalized);
    }
    return dispatch(m_controller.pointerRelease(normalized));
}

bool KWinInteractionFilter::pointerAxis(KWin::PointerAxisEvent *event)
{
    if (routeAxis(event)) {
        return true;
    }
    // ADR-0463: a wheel left over a dropped title bar must not scroll the
    // client underneath it.
    return event && m_titleOverlay && m_titleOverlay->pointerAxis(event);
}

bool KWinInteractionFilter::routeAxis(KWin::PointerAxisEvent *event)
{
    // ADR-0131: wheel roll-up over shared chrome and member handlebars. KWin
    // reports a wheel turned away from the user as a negative vertical delta
    // unless natural scrolling inverted it, so the physical direction decides.
    if (!event || event->orientation != Qt::Vertical || m_controller.active()) {
        return false;
    }
    const qreal awayFromUser = event->inverted ? event->delta : -event->delta;
    if (m_chromeRouter
        && dispatchChrome(m_chromeRouter->pointerWheel(event->position, event->modifiers,
                                                       awayFromUser))) {
        return true;
    }
    // ADR-0203: a wheel over an iconified window's chip unrolls it; a wheel
    // away from the user over an independent window's decoration title bar
    // rolls that window up before native KDecoration sees the event, and over
    // a zoomed member's title (group chrome hidden) rolls up its container
    // (ADR-0282; the session's titleWheelRoute() decides which).
    if (m_iconify.chipRouter
        && dispatchChip(m_iconify.chipRouter->pointerWheel(event->position, event->modifiers,
                                                           awayFromUser))) {
        return true;
    }
    if (m_iconify.titleWheelTarget && m_iconify.iconify && awayFromUser > 0.0
        && event->modifiers == Qt::NoModifier) {
        const auto windowId = m_iconify.titleWheelTarget(event->position);
        if (windowId && !windowId->isEmpty()) {
            m_iconify.iconify(*windowId);
            return true;
        }
    }
    return false;
}

bool KWinInteractionFilter::keyboardKey(KWin::KeyboardKeyEvent *event)
{
    if (!event) {
        return false;
    }
    hideOnScreenKeyboardForHardwareKey(event);
    if (m_chromeRouter && m_chromeRouter->active()
        && event->state != KWin::KeyboardKeyState::Released
        && event->key == Qt::Key_Escape) {
        return dispatchChrome(m_chromeRouter->cancel());
    }
    if (m_iconify.chipRouter && m_iconify.chipRouter->active()
        && event->state != KWin::KeyboardKeyState::Released
        && event->key == Qt::Key_Escape) {
        return dispatchChip(m_iconify.chipRouter->cancel());
    }
    return dispatch(m_controller.keyEvent(
        {.key = event->key,
         .modifiers = event->modifiers,
         .pressed = event->state != KWin::KeyboardKeyState::Released,
         .autoRepeat = event->state == KWin::KeyboardKeyState::Repeated}));
}

// ADR-0204: a physical key press means the user has a keyboard, so the
// on-screen one leaves. Keys the on-screen keyboard forwards never pass
// through the filters (KWin notifies the seat directly), so they cannot
// hide it; only a real or injected device key does.
void KWinInteractionFilter::hideOnScreenKeyboardForHardwareKey(KWin::KeyboardKeyEvent *event)
{
    if (event->state != KWin::KeyboardKeyState::Pressed || event->device == nullptr
        || !event->device->isKeyboard()) {
        return;
    }
    auto *inputMethod = KWin::kwinApp()->inputMethod();
    if (inputMethod != nullptr && inputMethod->isVisible()) {
        inputMethod->hide();
    }
}

bool KWinInteractionFilter::earlyKeyboardKey(KWin::KeyboardKeyEvent *event)
{
    if (!event || !m_input) {
        return false;
    }
    // A native move the pen drives has the pen's position, not the mouse
    // cursor's, and its motion and lift arrive as tablet events: adopt it
    // for the pen so that lift commits the dock (owner, 2026-09-28: the
    // preview appeared but the drop never happened).
    // KWin's move/resize filter consumes a pen-driven move's motion before
    // this filter, so KWin's tablet position is the current one.
    const bool pen = tabletDrivesInput() && m_input->tablet() != nullptr;
    const bool adopted = observeLateShiftTakeover(
        event->modifiers, pen ? m_input->tablet()->position() : m_input->globalPointer());
    if (adopted && pen && m_controller.active()) {
        m_tabletGesture = true;
    }
    return adopted;
}

bool KWinInteractionFilter::earlyPointerMotion(KWin::PointerMotionEvent *event)
{
    if (!event) {
        return false;
    }
    m_penIsLastPointer = false;
    return observeLateShiftTakeover(event->modifiers, event->position);
}

bool KWinInteractionFilter::earlyPointerButton(KWin::PointerButtonEvent *event)
{
    if (!event) {
        return false;
    }
    m_penIsLastPointer = false;
    return observeLateShiftTakeover(event->modifiers, event->position);
}

bool KWinInteractionFilter::observeLateShiftTakeover(Qt::KeyboardModifiers modifiers,
                                                     const QPointF &position)
{
    // AGENT-GUARD: `isInteractiveMove()` excludes resizes (gravity != None) -
    // a resize's own finishInteractiveMoveResize path never applies
    // Shift-adds-Custom-tile (that branch is guarded by `wasMove`, per
    // window.cpp), so a resize is never a competing gesture here and must
    // never be handed an identity, or the detector would arm against it.
    auto *const activeWorkspace = KWin::workspace();
    auto *const movingWindow = activeWorkspace ? activeWorkspace->moveResizeWindow() : nullptr;
    auto *const competingMove = (movingWindow && movingWindow->isInteractiveMove())
        ? movingWindow : nullptr;
    if (!m_lateShiftDetector.observe(competingMove, modifiers)) {
        return false;
    }
    // AGENT-CONTRACT: consuming this event here - strictly before
    // InteractiveMoveResize - is what keeps KWin's own tracked
    // `m_interactiveMoveResize.modifiers` frozen at whatever it was a moment
    // ago: KWin::MoveResizeFilter (the only code that ever updates it) never
    // gets to see this event at all once we return true. cancel() below runs
    // finishInteractiveMoveResize(cancel=true) synchronously, whose second,
    // unconditional `wasMove && Shift` check therefore reads the frozen
    // (pre-takeover) value and never applies Custom-tile.
    competingMove->cancelInteractiveMoveResize();
    if (m_takeoverSource) {
        // The genuinely moving window is the drag source. Its identity must
        // come from KWin's move owner, never from a pointer hit-test: the
        // cancel above snapped it back to its pre-drag frame, so the pointer
        // now usually hovers the intended *target* container - adopting that
        // window would dock or detach a stranger (observed as "the drop kicks
        // a window out of the wrong container").
        static_cast<void>(dispatch(
            m_controller.adoptDrag(m_takeoverSource(competingMove), position)));
    } else {
        static_cast<void>(dispatch(m_controller.adoptDrag(position)));
    }
    return true;
}

bool KWinInteractionFilter::dispatchChrome(ChromePointerDecision decision)
{
    if (m_chromeSink && hasChromeDecisionOutput(decision)) {
        m_chromeSink(decision);
    }
    return decision.consumed;
}

bool KWinInteractionFilter::dispatchChip(IconChipPointerDecision decision)
{
    if (m_iconify.chipSink && hasIconChipDecisionOutput(decision)) {
        m_iconify.chipSink(decision);
    }
    return decision.consumed;
}

bool KWinInteractionFilter::dispatch(HybridInput::InteractionDecision decision)
{
    if (m_sink) {
        for (const auto &intent : std::as_const(decision.intents)) {
            m_sink(intent);
        }
    }
    return decision.consumed;
}

} // namespace QindaQt::Compositor::KWinIntegration

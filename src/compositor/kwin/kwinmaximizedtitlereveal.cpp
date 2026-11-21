// SPDX-License-Identifier: GPL-3.0-or-later
#include "kwinmaximizedtitlereveal.h"

#include "kwinchromemanager.h"
#include "kwinwindowtitleoverlay.h"
#include "managedwindowregistry.h"

#include <core/output.h>
#include <input.h>
#include <input_event.h>
#include <input_event_spy.h>
#include <window.h>
#include <workspace.h>

#include <QEasingCurve>
#include <QUuid>

#include <algorithm>
#include <utility>

namespace QindaQt::Compositor::KWinIntegration {
namespace {

// Rows below the top of the bar's place that still ask for it. With no panel
// above the window this is the whole trigger zone: the pointer pushed against
// the screen edge.
constexpr qreal TriggerDepth = 2.0;
// No panel is thicker than this, so a pointer farther from the top of its
// output cannot be in any trigger zone and the stack is not walked at all.
constexpr qreal TriggerReach = 160.0;

bool presentable(const KWin::Window *window)
{
    return window && !window->isDeleted() && window->isOnCurrentActivity()
        && window->isOnCurrentDesktop() && !window->isMinimized() && !window->isHidden()
        && !window->isHiddenByShowDesktop() && window->readyForPainting();
}

QString nativeId(const KWin::Window *window)
{
    return window->internalId().toString(QUuid::WithoutBraces);
}

// How far below the top of `frame` a panel covering the bar's place reaches.
// An auto-hidden top panel slides in over a maximized window; the bar then
// drops out from under the panel instead of behind it.
qreal panelOverlap(const KWin::Window *target, const QRectF &frame, qreal barHeight)
{
    const QRectF place(frame.left(), frame.top(), frame.width(), barHeight);
    qreal bottom = frame.top();
    for (const auto *window : KWin::workspace()->stackingOrder()) {
        if (window == target || !window->isDock() || !presentable(window)) {
            continue;
        }
        const QRectF panel = window->frameGeometry();
        // A top bar, not a corner widget: it must span most of the place.
        if (panel.intersects(place) && panel.top() <= frame.top() + 1.0
            && panel.intersected(place).width() >= place.width() / 2.0) {
            bottom = std::max(bottom, panel.bottom());
        }
    }
    return std::min(bottom - frame.top(), frame.height() / 2.0);
}

} // namespace

class KWinMaximizedTitleReveal::Spy final : public KWin::InputEventSpy
{
public:
    explicit Spy(KWinMaximizedTitleReveal &owner)
        : m_owner(owner)
    {
    }

    void pointerMotion(KWin::PointerMotionEvent *event) override
    {
        if (event) {
            m_owner.pointerMoved(event->position, event->buttons);
        }
    }

    void pointerButton(KWin::PointerButtonEvent *event) override
    {
        if (!event) {
            return;
        }
        if (event->state == KWin::PointerButtonState::Pressed) {
            m_owner.pointerPressed(event->position);
        } else {
            m_owner.pointerReleased(event->buttons);
        }
    }

private:
    KWinMaximizedTitleReveal &m_owner;
};

KWinMaximizedTitleReveal::KWinMaximizedTitleReveal(ManagedWindowRegistry &registry,
                                                   KWinChromeManager &chrome,
                                                   QObject *parent)
    : QObject(parent)
    , m_registry(registry)
    , m_chrome(chrome)
    , m_windowOverlay(std::make_unique<KWinWindowTitleOverlay>())
{
    m_clock.start();
    m_deadline.setSingleShot(true);
    connect(&m_deadline, &QTimer::timeout, this, &KWinMaximizedTitleReveal::expire);
    m_slide.setInterval(16);
    connect(&m_slide, &QTimer::timeout, this, &KWinMaximizedTitleReveal::advanceSlide);
    connect(m_windowOverlay.get(), &KWinWindowTitleOverlay::heldChanged, this,
            [this](bool held) {
                m_policy.setHeld(held, now());
                arm(m_policy.expire(now()));
                synchronize();
            });
    // Queued: the overlay reports from inside KWin's own signal emissions
    // (closed, maximizedChanged), where nothing should be torn down.
    connect(m_windowOverlay.get(), &KWinWindowTitleOverlay::invalidated, this,
            &KWinMaximizedTitleReveal::revalidate, Qt::QueuedConnection);
    connect(&m_chrome, &KWinChromeManager::chromePlansPublished, this,
            &KWinMaximizedTitleReveal::revalidate);
    if (auto *const input = KWin::input()) {
        m_spy = std::make_unique<Spy>(*this);
        input->installInputEventSpy(m_spy.get());
    }
}

KWinMaximizedTitleReveal::~KWinMaximizedTitleReveal()
{
    // InputEventSpy's destructor uninstalls it; do that while the members
    // its callbacks use are still alive.
    m_spy.reset();
    dismiss();
}

TitleOverlayInput *KWinMaximizedTitleReveal::windowInput() const
{
    return m_windowOverlay.get();
}

void KWinMaximizedTitleReveal::setMotionDuration(int milliseconds)
{
    m_motionMs = std::clamp(milliseconds, 0, 400);
}

void KWinMaximizedTitleReveal::releaseSceneItems() noexcept
{
    m_windowOverlay->releaseSceneItems();
    dismiss();
}

void KWinMaximizedTitleReveal::dismiss()
{
    m_deadline.stop();
    m_policy.reset();
    dropPresentation();
}

QJsonObject KWinMaximizedTitleReveal::diagnostics() const
{
    if (!m_presented) {
        return {{QStringLiteral("kind"), QString{}}, {QStringLiteral("progress"), 0.0}};
    }
    const bool window = m_presented->kind == TitleRevealCandidate::Kind::Window;
    QJsonObject result = window
        ? m_windowOverlay->diagnostics()
        : QJsonObject{{QStringLiteral("sceneItemVisible"),
                       m_chrome.overlayVisible(m_presented->id)
                           && m_chrome.titleReveal(m_presented->id).shownRows() > 0.0}};
    result.insert(QStringLiteral("kind"),
                  window ? QStringLiteral("window") : QStringLiteral("container"));
    result.insert(QStringLiteral("id"), m_presented->id);
    result.insert(QStringLiteral("progress"), m_progress);
    result.insert(QStringLiteral("x"), m_presented->band.x());
    result.insert(QStringLiteral("y"), m_presented->band.y());
    result.insert(QStringLiteral("width"), m_presented->band.width());
    result.insert(QStringLiteral("height"), m_presented->band.height());
    return result;
}

std::optional<TitleRevealCandidate> KWinMaximizedTitleReveal::candidateFor(
    KWin::Window *window, const QRectF &output) const
{
    if (!presentable(window)) {
        return std::nullopt;
    }
    const QRectF frame = window->frameGeometry();
    if (const qreal height = KWinWindowTitleOverlay::hiddenTitleHeight(window); height > 0.0) {
        // A bar already shown keeps its place; see raiseBandOffset().
        const bool shown = m_windowOverlay->window() == window;
        const qreal offset = std::max(shown ? m_windowOverlay->bandOffset() : 0.0,
                                      panelOverlap(window, frame, height));
        const QRectF band(frame.left(), frame.top() + offset, frame.width(), height);
        return TitleRevealCandidate{
            .kind = TitleRevealCandidate::Kind::Window,
            .id = nativeId(window),
            .triggerZone = QRectF(band.left(), output.top(), band.width(),
                                  band.top() - output.top() + TriggerDepth),
            .band = band,
        };
    }
    if (!m_containersAutoHide) {
        return std::nullopt;
    }
    const QString windowId = m_registry.windowId(window);
    const QString containerId = m_registry.window(windowId) == window
        ? m_registry.owner(windowId) : QString{};
    if (containerId.isEmpty()) {
        return std::nullopt;
    }
    const QRectF band = m_chrome.titleRevealBand(containerId);
    if (!band.isValid() || !m_chrome.overlayVisible(containerId)) {
        return std::nullopt;
    }
    return TitleRevealCandidate{
        .kind = TitleRevealCandidate::Kind::Container,
        .id = containerId,
        .triggerZone = QRectF(band.left(), output.top(), band.width(),
                              band.top() - output.top() + TriggerDepth),
        .band = band,
    };
}

std::optional<TitleRevealCandidate> KWinMaximizedTitleReveal::candidateAt(
    const QPointF &position) const
{
    auto *const workspace = KWin::workspace();
    const auto *const output = workspace ? workspace->outputAt(position) : nullptr;
    if (!output) {
        return std::nullopt;
    }
    const QRectF outputGeometry(output->geometry());
    if (!outputGeometry.contains(position)
        || position.y() - outputGeometry.top() > TriggerReach) {
        return std::nullopt;
    }
    // Top-down: the topmost hidden bar whose trigger zone holds the pointer.
    // AGENT-NOTE: a window stacked above that covers the bar's place is not
    // looked for. The bar is a child of its own window in the scene, so it
    // drops behind such a window, and its input is offered only where its
    // window is the input owner; revealing it there is merely unseen.
    const auto &stack = workspace->stackingOrder();
    for (auto iterator = stack.crbegin(); iterator != stack.crend(); ++iterator) {
        auto *const window = *iterator;
        if (!window || window->output() != output) {
            continue;
        }
        const auto candidate = candidateFor(window, outputGeometry);
        if (candidate && candidate->triggerZone.contains(position)) {
            return candidate;
        }
    }
    return std::nullopt;
}

std::optional<TitleRevealCandidate> KWinMaximizedTitleReveal::refreshed(
    const TitleRevealCandidate &candidate) const
{
    auto *const workspace = KWin::workspace();
    if (!workspace) {
        return std::nullopt;
    }
    KWin::Window *window = nullptr;
    if (candidate.kind == TitleRevealCandidate::Kind::Window) {
        window = workspace->findWindow(QUuid::fromString(candidate.id));
    } else {
        // Any presentable member stands for its container.
        const auto &stack = workspace->stackingOrder();
        for (auto iterator = stack.crbegin(); iterator != stack.crend(); ++iterator) {
            if (presentable(*iterator)
                && m_registry.owner(m_registry.windowId(*iterator)) == candidate.id) {
                window = *iterator;
                break;
            }
        }
    }
    if (!window || !window->output()) {
        return std::nullopt;
    }
    const auto current = candidateFor(window, QRectF(window->output()->geometry()));
    return current && current->sameTarget(candidate) ? current : std::nullopt;
}

void KWinMaximizedTitleReveal::pointerMoved(const QPointF &position, Qt::MouseButtons buttons)
{
    m_pointer = position;
    // With both options off and nothing on screen there is nothing to find.
    if (!m_windowsAutoHide && !m_containersAutoHide && !m_presented
        && m_policy.phase() == TitleRevealPolicy::Phase::Hidden) {
        return;
    }
    m_windowOverlay->pointerAt(position);
    std::optional<TitleRevealCandidate> candidate;
    if (const auto shown = m_policy.shown()) {
        // The shown bar's rectangles can move under it (a panel slid in), and
        // its window can stop qualifying with no signal reaching us (it was
        // minimized, or moved to another desktop).
        if (const auto current = refreshed(*shown)) {
            m_policy.updateShown(*current);
        } else {
            m_deadline.stop();
            m_policy.reset();
        }
    }
    // AGENT-GUARD: never arm while a button is down. That motion is a drag
    // someone owns (a text selection reaching the top edge), and a bar
    // dropping under it would take the rest of the drag away from its owner.
    if (!m_policy.shown() && buttons == Qt::NoButton) {
        candidate = candidateAt(position);
    }
    arm(m_policy.pointerMoved(position, candidate, now()));
    synchronize();
}

void KWinMaximizedTitleReveal::pointerReleased(Qt::MouseButtons buttons)
{
    if (buttons != Qt::NoButton || !m_windowOverlay->held()) {
        return;
    }
    // Queued: this spy runs before the filter that normally forwards the
    // release to the bar. Only a release nobody forwarded (a popup grab
    // swallowed it) still finds the press held afterwards.
    QMetaObject::invokeMethod(this, [this] {
        if (KWin::input() && KWin::input()->qtButtonStates() == Qt::NoButton) {
            m_windowOverlay->releaseLostPress();
        }
    }, Qt::QueuedConnection);
}

void KWinMaximizedTitleReveal::pointerPressed(const QPointF &position)
{
    m_pointer = position;
    m_policy.pointerPressed(position);
    synchronize();
}

void KWinMaximizedTitleReveal::arm(int delayMs)
{
    if (delayMs == TitleRevealPolicy::NoDeadline) {
        m_deadline.stop();
    } else {
        m_deadline.start(delayMs);
    }
}

void KWinMaximizedTitleReveal::expire()
{
    arm(m_policy.expire(now()));
    synchronize();
}

void KWinMaximizedTitleReveal::revalidate()
{
    if (const auto shown = m_policy.shown()) {
        const auto current = refreshed(*shown);
        if (!current) {
            m_deadline.stop();
            m_policy.reset();
        } else {
            m_policy.updateShown(*current);
        }
    }
    if (m_presented
        && (!refreshed(*m_presented)
            || (m_presented->kind == TitleRevealCandidate::Kind::Window
                && m_windowOverlay->stale()))) {
        // A replaced decoration qualifies again at once; drop the image made
        // from the old one and let the policy present the new one.
        dropPresentation();
    }
    synchronize();
}

void KWinMaximizedTitleReveal::synchronize()
{
    const auto wanted = m_policy.shown();
    if (wanted && m_presented && wanted->sameTarget(*m_presented)) {
        m_presented = wanted;
        if (wanted->kind == TitleRevealCandidate::Kind::Window && m_windowOverlay->window()) {
            m_windowOverlay->raiseBandOffset(
                wanted->band.top() - m_windowOverlay->window()->frameGeometry().top());
        }
        if (m_slideGoal != 1.0) {
            startSlide(1.0);
        }
        return;
    }
    if (wanted) {
        // A different bar: the old one leaves at once so only one is shown.
        dropPresentation();
        present(*wanted);
        return;
    }
    if (m_presented && m_slideGoal != 0.0) {
        startSlide(0.0);
    }
}

void KWinMaximizedTitleReveal::present(const TitleRevealCandidate &candidate)
{
    if (candidate.kind == TitleRevealCandidate::Kind::Window) {
        auto *const window = KWin::workspace()->findWindow(QUuid::fromString(candidate.id));
        if (!window
            || !m_windowOverlay->show(window,
                                      candidate.band.top() - window->frameGeometry().top())) {
            m_policy.reset();
            return;
        }
    }
    m_presented = candidate;
    m_progress = 0.0;
    m_slideGoal = 0.0;
    startSlide(1.0);
}

void KWinMaximizedTitleReveal::startSlide(qreal goal)
{
    m_slideFrom = m_progress;
    m_slideGoal = goal;
    if (m_motionMs <= 0 || qFuzzyCompare(m_progress + 1.0, goal + 1.0)) {
        m_slide.stop();
        m_progress = goal;
        applyProgress();
        return;
    }
    m_slideClock.start();
    m_slide.start();
}

void KWinMaximizedTitleReveal::advanceSlide()
{
    // A slide that started part-way (the pointer came back while the bar was
    // leaving) takes proportionally less time.
    const qreal distance = std::abs(m_slideGoal - m_slideFrom);
    const qreal duration = std::max<qreal>(1.0, m_motionMs * distance);
    const qreal fraction = std::min<qreal>(1.0, qreal(m_slideClock.elapsed()) / duration);
    if (fraction >= 1.0) {
        m_slide.stop();
        m_progress = m_slideGoal;
    } else {
        m_progress = m_slideFrom + (m_slideGoal - m_slideFrom)
            * QEasingCurve(QEasingCurve::OutCubic).valueForProgress(fraction);
    }
    applyProgress();
}

void KWinMaximizedTitleReveal::applyProgress()
{
    if (!m_presented) {
        return;
    }
    if (m_progress <= 0.0 && m_slideGoal == 0.0) {
        dropPresentation();
        return;
    }
    if (m_presented->kind == TitleRevealCandidate::Kind::Window) {
        m_windowOverlay->setProgress(m_progress);
    } else {
        m_chrome.setTitleRevealProgress(m_presented->id, m_progress);
    }
}

void KWinMaximizedTitleReveal::dropPresentation()
{
    m_slide.stop();
    // AGENT-GUARD: cleared before hide(). hide() reports heldChanged, whose
    // handler synchronizes; with the old presentation still recorded it
    // would act on a bar that is half torn down.
    const auto presented = std::exchange(m_presented, std::nullopt);
    m_progress = 0.0;
    m_slideFrom = 0.0;
    m_slideGoal = 0.0;
    if (!presented) {
        return;
    }
    if (presented->kind == TitleRevealCandidate::Kind::Window) {
        m_windowOverlay->hide();
    } else {
        m_chrome.setTitleRevealProgress(presented->id, 0.0);
    }
}

} // namespace QindaQt::Compositor::KWinIntegration

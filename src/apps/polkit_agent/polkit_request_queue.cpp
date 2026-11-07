// SPDX-License-Identifier: GPL-3.0-or-later
#include "polkit_request_queue.h"

#include <utility>

namespace QindaQt::Apps::PolkitAgent {

PolkitRequestQueue::PolkitRequestQueue(ControllerFactory factory, QObject *parent)
    : QObject(parent)
    , m_factory(std::move(factory))
{
}

void PolkitRequestQueue::enqueue(AuthenticationRequest request)
{
    m_pending.push_back(std::move(request));
    if (!m_active) {
        activateNext();
    }
}

bool PolkitRequestQueue::isValid(const AuthenticationRequest &request) const
{
    return !m_validator || m_validator(request);
}

void PolkitRequestQueue::dropDeadPending()
{
    for (auto it = m_pending.begin(); it != m_pending.end();) {
        if (isValid(*it)) {
            ++it;
            continue;
        }
        const AuthenticationRequest dead = std::move(*it);
        it = m_pending.erase(it);
        Q_EMIT requestDropped(dead);
    }
}

void PolkitRequestQueue::activateNext()
{
    // AGENT-GUARD: a request whose caller died while it waited must never
    // prompt; polkit-qt's cancelAuthentication() carries no cookie, so this
    // filter is what keeps a dead cookie off the screen.
    dropDeadPending();
    if (m_pending.empty()) {
        return;
    }
    m_activeRequest = std::move(m_pending.front());
    m_pending.pop_front();
    m_active = m_factory(m_activeRequest);
    // AGENT-GUARD: connect before start() so a synchronous first-attempt
    // failure (an empty identity list, say) still reaches this lambda rather
    // than leaving the queue permanently stuck on a controller that can
    // never complete.
    connect(m_active.get(), &PolkitAttemptController::completed, this, [this](bool) {
        // AGENT-GUARD: this runs inside the controller's completed(), itself
        // inside its attempt's completed(); reset() would destroy both while
        // they are still emitting. deleteLater() keeps them alive until the
        // emission has unwound.
        m_active->disconnect(this);
        m_active.release()->deleteLater();
        // Checked after activateNext(): it may drop dead requests and leave
        // nothing to activate even though m_pending was non-empty.
        activateNext();
        if (!m_active) {
            Q_EMIT queueIdle();
        }
    });
    Q_EMIT requestActivated(m_activeRequest, m_active.get());
    m_active->start();
}

void PolkitRequestQueue::cancelActive()
{
    if (m_active) {
        m_active->cancelExternally();
    }
}

void PolkitRequestQueue::handlePolkitCancel()
{
    const qsizetype outstanding = pendingCount() + (m_active ? 1 : 0);
    const qsizetype pendingBefore = pendingCount();
    dropDeadPending();
    if (pendingCount() != pendingBefore) {
        return; // the cancelled request was a queued one; A stays.
    }
    if (m_active && !isValid(m_activeRequest)) {
        cancelActive();
    } else if (outstanding == 1) {
        cancelActive();
    }
}

} // namespace QindaQt::Apps::PolkitAgent

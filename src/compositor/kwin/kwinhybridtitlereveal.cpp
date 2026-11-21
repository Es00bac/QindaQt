// SPDX-License-Identifier: GPL-3.0-or-later
//
// Auto-hidden maximized title bars for KWinHybridSession (ADR-0463): the
// session owns the reveal coordinator, tells container placement to give a
// maximized container's title rows to its content, and tells the chrome
// manager which published rows are therefore hidden.
//
// AGENT-NOTE: a further translation unit of KWinHybridSession, split like its
// siblings (kwinhybridiconify.cpp, kwinhybridshade.cpp) to keep the session
// under the source-shape limit.

#include "kwinhybridsession.h"

#include "hybridcontainerplacement.h"
#include "kwinchromemanager.h"
#include "kwininteractionfilter.h"
#include "kwinmaximizedtitlereveal.h"

#include "qindaqt/hybrid_chrome/chrometypes.h"

#include <QtMath>

namespace QindaQt::Compositor::KWinIntegration {
namespace {

// AGENT-GUARD: the rows a container's shared title row and its top border
// reserve above the content. Must equal the top content inset sceneMetrics()
// (kwinhybridsession.cpp) derives from the same default ChromeMetrics; a
// different value would leave a strip of the row inside the maximize area or
// push the members' own top rows out of it.
int containerTitleRows()
{
    const HybridChrome::ChromeMetrics metrics;
    return qRound(metrics.outerBorder + metrics.titleBarHeight);
}

} // namespace

void KWinHybridSession::initializeTitleReveal()
{
    if (!m_chromeManager || !m_inputFilter) {
        return;
    }
    m_titleReveal = std::make_unique<KWinMaximizedTitleReveal>(m_registry, *m_chromeManager);
    m_inputFilter->setTitleOverlayInput(m_titleReveal->windowInput());
}

void KWinHybridSession::shutdownTitleReveal() noexcept
{
    // The filter borrows the coordinator's input object; withdraw it first.
    if (m_inputFilter) {
        m_inputFilter->setTitleOverlayInput(nullptr);
    }
    m_titleReveal.reset();
}

void KWinHybridSession::releaseTitleRevealSceneItems() noexcept
{
    if (m_titleReveal) {
        m_titleReveal->releaseSceneItems();
    }
}

void KWinHybridSession::setTitleAutoHide(bool windows, bool containers, int motionMs)
{
    if (m_titleReveal) {
        m_titleReveal->setMotionDuration(motionMs);
        m_titleReveal->setWindowsAutoHide(windows);
        m_titleReveal->setContainersAutoHide(containers);
    }
    if (m_containerTitleAutoHide == containers) {
        return;
    }
    m_containerTitleAutoHide = containers;
    if (m_titleReveal) {
        m_titleReveal->dismiss();
        m_titleReveal->setContainersAutoHide(containers);
    }
    if (!m_placement) {
        return;
    }
    m_placement->setMaximizedTitleOffset(containers ? containerTitleRows() : 0);
    if (!ready()) {
        return;
    }
    // Containers that are maximized right now move to the new frame at once.
    for (const auto &failure : m_placement->refreshMaximizedAreas()) {
        qWarning("QindaQt maximized title option could not re-fit a container: %s",
                 qPrintable(failure));
    }
    synchronizeChrome();
    Q_EMIT shellVisibilityStateChanged();
}

QJsonObject KWinHybridSession::titleRevealDiagnostics() const
{
    return m_titleReveal ? m_titleReveal->diagnostics() : QJsonObject{};
}

void KWinHybridSession::synchronizeTitleReveal()
{
    if (!m_chromeManager || !m_placement) {
        return;
    }
    for (const auto &containerId : m_runtime->topology().containerIds()) {
        m_chromeManager->setTitleHiddenOffset(
            containerId, m_placement->maximizedTitleOffset(containerId));
    }
    if (m_titleReveal) {
        // The plans just published may have ended a presented bar.
        m_titleReveal->revalidate();
    }
}

} // namespace QindaQt::Compositor::KWinIntegration

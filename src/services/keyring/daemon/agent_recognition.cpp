// SPDX-License-Identifier: GPL-3.0-or-later
#include "agent_recognition.h"
namespace qindaqt::keyring::service {
namespace {
struct Agent { QLatin1StringView executable, display; };
// ADR-0467 "Agent recognition". Extend here only; exact, case-sensitive basenames.
constexpr Agent knownAgents[] = {
    {QLatin1StringView("claude"), QLatin1StringView("Claude Code")},
    {QLatin1StringView("codex"), QLatin1StringView("Codex")},
    {QLatin1StringView("gemini"), QLatin1StringView("Gemini CLI")},
    {QLatin1StringView("agy"), QLatin1StringView("Antigravity")},
    {QLatin1StringView("antigravity"), QLatin1StringView("Antigravity")},
    {QLatin1StringView("hermes"), QLatin1StringView("Hermes")},
};
}
QString agentForExecutable(const QString &executable) {
    const auto name = executableBasename(executable);
    for (const auto &agent : knownAgents)
        if (name == agent.executable) return QString(agent.display);
    return {};
}
QString recognisedAgent(const RequesterIdentity &requester) {
    for (const auto &process : requester.lineage) {
        const auto agent = agentForExecutable(process.executable);
        if (!agent.isEmpty()) return agent;
    }
    return {};
}
}

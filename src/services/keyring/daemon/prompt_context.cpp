// SPDX-License-Identifier: GPL-3.0-or-later
#include "prompt_context.h"
#include <qindaqt/services/keyring_protocol/prompt_metadata.h>
namespace qindaqt::keyring::service {
namespace {
// Fixed wording shown by the dialog. QMP3 has no field for this fact, so it
// rides in reasonSource (when a reason exists) or agent (when none does).
const QString sshSourceSuffix = QStringLiteral(" (arrived through an SSH login)");
const QString sshAgentName = QString(protocol::RemoteSshAgentName);
}
PromptContext admitPromptContext(const ReasonRegistry &reasons, const RequesterIdentity &requester) {
    PromptContext context;
    context.agent = recognisedAgent(requester);
    if (const auto declared = reasons.resolve(requester.lineage)) {
        context.reason = declared->text;
        context.reasonSource = declared->source;
    }
    // AGENT-GUARD: observed context only (ADR-0467). A recognised local agent
    // keeps its own name; the SSH fact never replaces a reason or an agent.
    if (requester.arrivedOverSsh) {
        if (!context.reason.isEmpty()) context.reasonSource += sshSourceSuffix;
        else if (context.agent.isEmpty()) context.agent = sshAgentName;
    }
    return context;
}
void describePromptContext(protocol::PromptMetadata &metadata, const PromptContext &context) {
    metadata.reason = context.reason;
    metadata.reasonSource = context.reasonSource;
    metadata.agent = context.agent;
}
}

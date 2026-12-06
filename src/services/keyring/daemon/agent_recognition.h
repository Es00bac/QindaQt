// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "requester_identity.h"
#include <QString>

namespace qindaqt::keyring::service {
// Display name of the AI agent whose executable basename matches `executable`
// ("claude" -> "Claude Code", ...), or an empty string.
QString agentForExecutable(const QString &executable);
// Nearest match along the requester's lineage (the requester itself first).
// AGENT-GUARD: observed context only (ADR-0467). A renamed copy of any binary
// matches, and an agent started through an interpreter does not; the result
// may inform the dialog text but must never change what approval permits.
QString recognisedAgent(const RequesterIdentity &);
}

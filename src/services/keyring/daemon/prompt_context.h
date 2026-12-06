// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "agent_recognition.h"
#include "reason_registry.h"

namespace qindaqt::keyring::service {
// Why-context the daemon sends to the prompt dialog with a request (QMP3
// reason, reasonSource, agent). Captured when the prompt is admitted so a
// queued request keeps showing what was true when it was made. Display only.
struct PromptContext { QString reason, reasonSource, agent; };
PromptContext admitPromptContext(const ReasonRegistry &, const RequesterIdentity &);
void describePromptContext(protocol::PromptMetadata &, const PromptContext &);
}

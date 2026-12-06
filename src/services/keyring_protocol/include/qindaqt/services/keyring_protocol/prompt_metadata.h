// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
namespace qindaqt::keyring::protocol {
// AGENT-CONTRACT: QMP3 is a private daemon/helper pipe contract (the daemon's
// process_prompt_provider.cpp encodes, prompt/main.cpp decodes); deploy both
// together, QMP2 frames are rejected. All integers are big endian: PID/UID u32,
// five u16-length UTF-8 strings in member order, u8 parent count, u16-length
// parents, u16-length reason, reasonSource and agent, then a u8 flag set
// (bit0 adoptsLoginPassword; other bits must be zero). No trailing/NUL bytes.
// Process metadata is observed context, never executable or intent attestation.
// reason is free text a same-user process declared (ADR-0467); the helper shows
// it as the requester's own unverified words, never as daemon-attested intent.
inline constexpr qsizetype MaxPromptMetadataBytes = 16384;
inline constexpr qsizetype MaxPromptReasonBytes = 2048;
// AGENT-CONTRACT: the daemon (prompt_context.cpp) sends this exact agent value
// when the requester arrived through an SSH login and no local agent was
// recognised; the helper (prompt_controller.cpp) words that case differently.
inline constexpr QLatin1StringView RemoteSshAgentName{"A remote SSH session"};
struct PromptMetadata {
    QString label, caller, executable, operation, application;
    quint32 processId = 0, userId = 0;
    QStringList parents;
    // reason: declared English explanation, empty when none was declared.
    // reasonSource: who declared it, e.g. "qindaqt-keyring (PID 12)".
    // agent: display name of a recognised AI agent in the requester's observed
    // ancestry (e.g. "Claude Code"), empty when none was observed.
    QString reason, reasonSource, agent;
    // The daemon will rekey the unlocked default keyring to the retained,
    // previously rejected sign-in password after this unlock (ADR-0467).
    bool adoptsLoginPassword = false;
};
QByteArray encodePromptMetadata(const PromptMetadata &);
PromptMetadata decodePromptMetadata(QByteArray &);
// Display controls/bidi as visible escapes; callers must still use PlainText.
QString promptDisplayText(const QString &);
}

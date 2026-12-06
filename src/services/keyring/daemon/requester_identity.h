// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/services/keyring_protocol/prompt_metadata.h>
#include <QDBusConnection>
#include <QList>
namespace qindaqt::keyring::service {
// One observed process. A PID alone is never identity because the kernel
// recycles PIDs; every comparison also requires the same start time.
struct ProcessRef {
    quint32 pid = 0;
    quint64 started = 0;
    QString executable;
};
// A requester is followed through at most this many same-UID ancestors when
// looking for a declared reason or a known agent (ADR-0467).
inline constexpr int MaxLineageAncestors = 32;
struct RequesterIdentity {
    quint32 pid = 0, uid = 0;
    quint64 started = 0;
    QString executable;
    // Displayed context: at most six ancestors whose executables could be read.
    QStringList parents;
    // AGENT-NOTE: matching context, deliberately separate from `parents`. The
    // requester first, then up to MaxLineageAncestors same-UID ancestors,
    // nearest first. Entries keep PID + start time (and the executable when
    // readable) so declared reasons and agent names match the real process,
    // not a recycled PID. It is never displayed and never authorises anything.
    QList<ProcessRef> lineage;
    // Observed fact: the walk reached a process it could not read (another
    // user's, or one that hides its executable) whose kernel name is `sshd...`,
    // i.e. the request came from an SSH login, possibly from another machine.
    // Only that process's world-readable name is consulted; no environment,
    // argv, socket or remote host. Display context, never authority.
    bool arrivedOverSsh = false;
};
// Same-thread, bounded /proc reads and bus credentials. No argv, environment,
// script contents or secrets. Failed lookup never falls back to caller labels.
RequesterIdentity identifyRequester(const QDBusConnection &, const QString &owner);
RequesterIdentity identifyLocalRequester();
// Only the connection's own process (PID, start time, executable), without the
// ancestry walk. A null result (started == 0) means it could not be proven.
ProcessRef identifyBusProcess(const QDBusConnection &, const QString &owner);
bool requesterUnchanged(const QDBusConnection &, const QString &owner, const RequesterIdentity &);
void describeRequester(protocol::PromptMetadata &, const RequesterIdentity &);
// File name of an executable path; a trailing " (deleted)" (a replaced binary
// that is still running) is ignored. Empty for an empty path.
QString executableBasename(const QString &executable);
}

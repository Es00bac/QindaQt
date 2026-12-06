// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "requester_identity.h"
#include <QString>
#include <map>
#include <optional>

namespace qindaqt::keyring::service {
struct ResolvedReason { QString text, source; };
// Declared reasons (ADR-0467, org.qindaqt.Keyring1.DeclareReason). A same-UID
// process attaches one English sentence to keyring requests made by itself or
// its descendants; the dialog shows it as the requester's own, unverified words.
//
// Ownership: one same-thread object inside SecretService. Keys are unique bus
// names; each entry is bound to the declaring process (PID + start time) as
// read from /proc when it declared. The reason is display context only and is
// never rechecked at approval time.
// AGENT-CONTRACT: SecretService::ownerLost must call forget() for a vanished
// unique name, so a disconnected declarer can never colour a later prompt.
class ReasonRegistry {
public:
    static constexpr qsizetype MaxReasonCharacters = 600;
    static constexpr qsizetype MaxLiveDeclarations = 64;
    // Whitespace-normalised (runs, newlines and tabs become one space) and
    // trimmed text of at most MaxReasonCharacters characters that also fits
    // MaxPromptReasonBytes as UTF-8; empty when `reason` is only whitespace.
    // nullopt when out of bounds.
    static std::optional<QString> normalise(const QString &reason);
    // A reason that is empty after normalisation WITHDRAWS the caller's
    // declaration and returns true, also when it had none (idempotent; it needs
    // no provable process, because it only ever touches the caller's own entry).
    // Otherwise false, changing nothing, for an unprovable declarer, an
    // out-of-bounds reason, or a new connection while MaxLiveDeclarations are
    // live. A repeat call from the same unique name replaces its declaration and
    // is always allowed.
    bool declare(const QString &owner, const ProcessRef &declarer, const QString &reason);
    void forget(const QString &owner);
    // The nearest process in `lineage` (requester first) that has a live
    // declaration. When one process has several connections declaring, the
    // most recent declaration wins.
    std::optional<ResolvedReason> resolve(const QList<ProcessRef> &lineage) const;
    qsizetype size() const { return static_cast<qsizetype>(live_.size()); }
private:
    struct Declaration { ProcessRef process; ResolvedReason reason; quint64 sequence = 0; };
    std::map<QString, Declaration> live_;
    quint64 sequence_ = 0;
};
}

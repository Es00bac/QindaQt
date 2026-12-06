// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/services/keyring/secure_buffer.h>
#include <QString>
#include <span>

namespace qindaqt::keyring::service {
// Holds the sign-in token that the default collection rejected until the next
// successful interactive unlock re-keys the collection to it (ADR-0467).
//
// Ownership: one move-only SecureBuffer (locked, DONTDUMP, wiped on clear). The
// token is never copied, logged or written anywhere else. Thread-confined to the
// daemon's event loop. generation() changes on every retain and wipe so a delayed
// timer can tell that the token it was armed for is gone or was replaced.
//
// AGENT-GUARD: wipe() must run on explicit lock, session-owner loss, a rekey of
// the collection by any other path and rekey failure; the destructor covers exit.
class LoginPasswordAdoption final {
public:
    // Replaces and wipes any earlier token.
    void retain(QString collectionId, SecureBuffer token);
    void wipe() noexcept;
    bool pending() const noexcept { return token_.size() != 0; }
    bool pendingFor(const QString &collectionId) const noexcept { return pending() && collection_ == collectionId; }
    const QString &collection() const noexcept { return collection_; }
    quint64 generation() const noexcept { return generation_; }
    std::span<const unsigned char> bytes() const noexcept { return token_.bytes(); }
    // Constant-time comparison; false when nothing is retained.
    bool matches(std::span<const unsigned char> password) const noexcept;
private:
    SecureBuffer token_;
    QString collection_;
    quint64 generation_ = 0;
};
}

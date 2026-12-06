// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/services/keyring/secure_buffer.h>
#include <QString>
#include <span>

namespace qindaqt::keyring::service {
// Holds the sign-in token that the default collection rejected, as a HINT, until the owner
// types a matching sign-in password into an unlock prompt and the collection is re-keyed to
// it (ADR-0467). The hint alone never changes a password: any same-UID process can plant
// one through the control socket, so only text the owner typed that equals it is acted on.
//
// Ownership: one move-only SecureBuffer (locked, DONTDUMP, wiped on clear). The
// token is never copied, logged or written anywhere else. Thread-confined to the
// daemon's event loop. generation() changes on every retain and wipe so a delayed
// timer can tell that the token it was armed for is gone or was replaced.
//
// AGENT-GUARD: wipe() must run on explicit lock, session-owner loss, a rekey of
// the collection by any other path and rekey failure; the destructor covers exit.
// Splits the helper's QKP1 answer to an unlock prompt that offered the sign-in field:
// u16 old length (keyring password, 1..4096), u16 new length (typed sign-in password,
// 0..4096), then the two UTF-8 byte strings. The frame is wiped on success. False for any
// malformed or oversized frame; the outputs are then left empty.
bool splitAdoptionFrame(SecureBuffer &frame, SecureBuffer &keyringPassword, SecureBuffer &signIn);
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

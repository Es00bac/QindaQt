// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service.h"
#include "daemon_log.h"
#include <QTimer>

namespace qindaqt::keyring::service {
// AGENT-NOTE (ADR-0467 "One password"): PAM's sign-in token was rejected by the default
// keyring because its password differs from the sign-in password. The daemon keeps the
// token in locked pages as a HINT only: nothing about the control socket proves the token
// came from PAM (any same-UID process can send one, and the real helper cannot even be
// identified through /proc because it is non-dumpable). The hint's sole effect is that the
// next unlock prompt offers a "Your sign-in password" field. When the owner types a
// password there that constant-time equals the hint, the unlocked keyring is re-keyed to it
// through the existing KDF-paced rekey (durable save required) and the hint is wiped.
// A planted or stale hint therefore cannot change a password: it would have to be typed.
void SecretService::retainRejectedLoginToken(const QString &collectionId, SecureBuffer token) {
    if (collectionId.isEmpty() || collectionId == QLatin1String("session")
        || collectionId != repository_.alias(QStringLiteral("default"))) {
        token.clear();
        return;
    }
    adoption_.retain(collectionId, std::move(token));
}
void SecretService::retireLoginTokenFor(const QString &collectionId) {
    if (adoption_.pendingFor(collectionId)) adoption_.wipe();
}
void SecretService::discardLoginToken() { adoption_.wipe(); }

void SecretService::interactiveUnlockSucceeded(const QString &id, std::span<const unsigned char> keyringPassword,
                                               std::span<const unsigned char> typedSignIn) {
    if (!adoption_.pendingFor(id)) return;
    if (adoption_.matches(keyringPassword)) { adoption_.wipe(); return; } // The hint is already the keyring password.
    if (typedSignIn.empty()) return; // The owner declined: unlock only, and keep the hint.
    if (!adoption_.matches(typedSignIn)) {
        // What the owner typed is not what the sign-in produced, so the hint is stale or
        // forged. Nothing is re-keyed and the hint ends here rather than nagging again.
        adoption_.wipe();
        keyringLog("typed sign-in password does not match the observed one; keyring password unchanged");
        return;
    }
    armLoginAdoption(adoption_.generation(), 0);
}

void SecretService::armLoginAdoption(quint64 generation, int attempt) {
    // The unlock that triggered this ran the KDF, and the ADR-0343 fan-out may run
    // more of them 550 ms apart. Wait for both: a refused KDF slot must never be
    // mistaken for a failed rekey, and the fan-out must not lose its own attempts.
    QTimer::singleShot(attempt == 0 ? 600 : 150, this, [this, generation, attempt] {
      guardedCallback("sign-in password adoption failed", [&] {
        if (adoption_.generation() != generation || !adoption_.pending()) return;
        const auto id = adoption_.collection();
        if (id != repository_.alias(QStringLiteral("default")) || !repository_.find(id) || repository_.locked(id)) {
            adoption_.wipe();
            return;
        }
        if (!relatedCollections_.isEmpty() || !repository_.kdfReady()) {
            if (attempt >= 60) adoption_.wipe(); else armLoginAdoption(generation, attempt + 1);
            return;
        }
        // AGENT-GUARD: rekey returns true only after the durable encrypted save was
        // acknowledged. A failure reloads (locks) the collection, so it is published like
        // any other state change and logged; the hint is wiped either way and never retried.
        bool saved = false;
        try {
            saved = repository_.rekey(id, adoption_.bytes());
        } catch (...) {
            adoption_.wipe();
            throw; // guardedCallback turns persistence uncertainty into a deliberate exit.
        }
        adoption_.wipe();
        notifyCollectionState(id);
        if (!saved) keyringLog("sign-in password adoption failed; keyring password unchanged");
      });
    });
}
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service.h"
#include <QCoreApplication>
#include <QTimer>

namespace qindaqt::keyring::service {
// AGENT-NOTE (ADR-0467 "One password"): PAM's sign-in token was rejected by the
// default keyring because its password differs from the sign-in password. The
// daemon keeps the token in locked pages; the first interactive unlock of the
// default keyring then re-keys it to that token so the next sign-in unlocks it.
// Only the token and its lifetime live here; the KDF-paced rekey is the existing
// CollectionRepository::rekey path with its durable-save requirement.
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

void SecretService::interactiveUnlockSucceeded(const QString &id, std::span<const unsigned char> password) {
    if (!adoption_.pendingFor(id)) return;
    if (adoption_.matches(password)) { adoption_.wipe(); return; } // Already the sign-in password.
    armLoginAdoption(adoption_.generation(), 0);
}

void SecretService::armLoginAdoption(quint64 generation, int attempt) {
    // The unlock that triggered this ran the KDF, and the ADR-0343 fan-out may run
    // more of them 550 ms apart. Wait for both: a refused KDF slot must never be
    // mistaken for a failed rekey, and the fan-out must not lose its own attempts.
    QTimer::singleShot(attempt == 0 ? 600 : 150, this, [this, generation, attempt] {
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
        // acknowledged. Any failure reloads (locks) the collection; the token is
        // wiped either way and never retried.
        try {
            (void)repository_.rekey(id, adoption_.bytes());
        } catch (const PersistenceError &) {
            adoption_.wipe();
            QCoreApplication::exit(1);
            return;
        } catch (const std::exception &) {
        }
        adoption_.wipe();
        notifyCollectionState(id);
    });
}
}

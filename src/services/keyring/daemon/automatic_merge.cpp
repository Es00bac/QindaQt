// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service.h"
#include "daemon_log.h"
#include <QCoreApplication>
#include <QScopeGuard>

namespace qindaqt::keyring::service {
// Shared by the explicit ConsolidateCollections method and the automatic merge:
// both must publish identical Secret Service change signals after the commit.
void SecretService::publishConsolidation(const QString &targetId, const std::set<std::string> &existing,
                                         const QStringList &retired) {
    const auto after = repository_.search(targetId, {});
    if (!after.authenticated)
        throw PersistenceError(); // Reopen durable state before another mutation.
    for (const auto &itemId : after.ids) {
        if (!existing.contains(itemId))
            signal(collectionPath(targetId), CollectionInterface, "ItemCreated",
                   {variantPath(itemPath(targetId, QString::fromStdString(itemId)))});
    }
    changed(collectionPath(targetId), CollectionInterface,
            {{"Items", QVariant::fromValue(paths(targetId, after))}});
    for (const auto &sourceId : retired)
        signal(Root, ServiceInterface, "CollectionDeleted", {variantPath(collectionPath(sourceId))});
    changed(Root, ServiceInterface, properties(Root, ServiceInterface));
}

// AGENT-CONTRACT (ADR-0467): called after every successful unlock (standard
// prompt, control socket, ADR-0343 fan-out) and on session attachment. A failed
// backup or refused merge leaves every collection exactly as it was; a backup failure is
// retried at the next unlock, a capacity refusal when a collection changes. Log lines are
// fixed event strings: item data is private.
//
// AGENT-GUARD: the merge only runs when the default alias resolves to the `login`
// collection. The PAM helper and the Secret portal hard-code `login`, so merging into any
// other collection would leave them pointing at a collection that is about to vanish.
void SecretService::mergeUnlockedCollections() {
    if (merging_) return;
    merging_ = true;
    const auto release = qScopeGuard([this] { merging_ = false; });
    const auto targetId = repository_.alias(QStringLiteral("default"));
    if (targetId.isEmpty() || !repository_.find(targetId) || repository_.locked(targetId)) return;
    if (targetId != QLatin1String("login")) {
        if (!mergeSkipLogged_) {
            mergeSkipLogged_ = true;
            keyringLog("automatic merge skipped: the default keyring is not the login collection");
        }
        return;
    }
    const auto before = repository_.search(targetId, {});
    if (!before.authenticated) return;
    const std::set<std::string> existing(before.ids.begin(), before.ids.end());
    QStringList retired;
    try {
        retired = repository_.mergeUnlocked();
        if (retired.isEmpty()) return;
        publishConsolidation(targetId, existing, retired);
        signal(Root, NativeInterface, "CollectionStateChanged",
               {variantPath(collectionPath(targetId)), repository_.locked(targetId),
                repository_.search(targetId, {}).authenticated});
    } catch (const PersistenceError &) {
        keyringLog("automatic merge: persistence not acknowledged; exiting to reload");
        QCoreApplication::exit(1); // Reload the durable catalog before accepting more mutations.
    } catch (const MergeRefused &) {
        keyringLog("automatic merge refused: the merged keyring would exceed its size limit");
    } catch (const std::exception &) {
        keyringLog("automatic merge skipped: backup unavailable or merge refused; will retry at the next unlock");
    }
}
}

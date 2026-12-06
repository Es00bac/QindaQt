// SPDX-License-Identifier: GPL-3.0-or-later
#include "collection_repository.h"
#include "keyring_backup.h"
#include <QDateTime>
#include <QUuid>
#include <openssl/crypto.h>
#include <map>
#include <set>
#include <stdexcept>

namespace qindaqt::keyring::service {
namespace {
bool sameSecret(const Item &left, const Item &right) {
    return left.secret.size() == right.secret.size() &&
        (left.secret.size() == 0 ||
         CRYPTO_memcmp(left.secret.bytes().data(), right.secret.bytes().data(),
                       left.secret.size()) == 0);
}
// Explicit consolidation (ADR-0346): same ID must mean the same stored item.
bool identical(const Item &left, const Item &right) {
    const auto &a = left.metadata, &b = right.metadata;
    return a.label == b.label && a.contentType == b.contentType &&
        a.creator == b.creator && a.created == b.created &&
        a.modified == b.modified && left.attributes == right.attributes &&
        sameSecret(left, right);
}
// Automatic merge (ADR-0467): item IDs are only locators, so identity is the
// label, attributes and secret. Timestamps, creator and content type are
// provenance and never decide whether two items are the same credential.
std::string contentKey(const Item &item) {
    std::string key = item.metadata.label;
    for (const auto &[name, value] : item.attributes) {
        key.push_back('\0'); key += name;
        key.push_back('\0'); key += value;
    }
    return key;
}
bool sameContent(const Item &left, const Item &right) {
    return left.metadata.label == right.metadata.label &&
        left.attributes == right.attributes && sameSecret(left, right);
}
Item copyOf(const Item &original, std::string id) {
    Item copied;
    copied.id = std::move(id);
    copied.metadata = original.metadata;
    copied.attributes = original.attributes;
    copied.secret = copySecret(original.secret);
    return copied;
}
std::vector<Item> planExplicit(CollectionStore &target,
                               const std::map<std::string, const Item *> &incoming) {
    std::vector<Item> additions;
    additions.reserve(incoming.size());
    for (const auto &[id, original] : incoming) {
        if (const auto *existing = target.item(id)) {
            if (!identical(*existing, *original))
                throw std::runtime_error("Consolidation conflict");
            continue; // A prior copy committed before source retirement.
        }
        additions.push_back(copyOf(*original, id));
    }
    return additions;
}
// Never refuses on an ID clash: a clashing item that is not already present by
// content keeps its data under a fresh ID. Items already in the target (a
// prior run copied them before it was interrupted) are skipped, which makes a
// retry idempotent whether or not their IDs were preserved.
//
// AGENT-GUARD: capacity is judged from the originals BEFORE any secret is copied and
// before the caller's backup hook runs. A merge that can never fit (item count or the
// 4 MiB plaintext bound) throws MergeRefused here, so it neither mlocks a second copy of
// the secrets nor writes a backup for a merge that cannot happen (ADR-0467).
std::vector<Item> planMerge(CollectionStore &target, const std::vector<const Item *> &incoming) {
    const auto all = target.search({});
    if (!all.authenticated) throw std::runtime_error("Consolidation unavailable");
    std::multimap<std::string, const Item *> present;
    std::set<std::string> taken;
    for (const auto &id : all.ids) {
        const auto *item = target.item(id);
        if (!item) throw std::runtime_error("Consolidation unavailable");
        present.emplace(contentKey(*item), item);
        taken.insert(id);
    }
    std::vector<const Item *> picked;
    std::vector<std::string> pickedIds;
    std::multimap<std::string, const Item *> staged;
    const auto known = [&](const std::string &key, const Item &candidate) {
        const auto [first, last] = present.equal_range(key);
        for (auto i = first; i != last; ++i) if (sameContent(*i->second, candidate)) return true;
        const auto [sFirst, sLast] = staged.equal_range(key);
        for (auto i = sFirst; i != sLast; ++i) if (sameContent(*i->second, candidate)) return true;
        return false;
    };
    for (const auto *original : incoming) {
        const auto key = contentKey(*original);
        if (known(key, *original)) continue;
        auto id = original->id;
        while (taken.contains(id))
            id = ("i" + QUuid::createUuid().toString(QUuid::Id128)).toStdString();
        taken.insert(id);
        picked.push_back(original);
        pickedIds.push_back(std::move(id));
        staged.emplace(key, original);
    }
    std::vector<Item> additions;
    if (picked.empty()) return additions;
    if (target.checkInsertBatch(picked, pickedIds) != StoreError::None)
        throw MergeRefused("Merged keyring would exceed its size limit");
    additions.reserve(picked.size());
    for (std::size_t i = 0; i < picked.size(); ++i) additions.push_back(copyOf(*picked[i], std::move(pickedIds[i])));
    return additions;
}
}

unsigned int CollectionRepository::consolidate(const QString &targetId,
                                               const QStringList &sourceIds,
                                               ConsolidationPolicy policy,
                                               const std::function<void()> &beforeCommit) {
    auto *target = find(targetId);
    if (!target || !target->storage || locked(targetId) ||
        sourceIds.isEmpty() || sourceIds.size() > 63)
        throw std::runtime_error("Consolidation unavailable");
    const bool merge = policy == ConsolidationPolicy::Merge;

    std::set<QString> uniqueSources;
    std::map<std::string, const Item *> uniqueItems;
    std::vector<const Item *> mergeItems;
    unsigned int sourceItemCount = 0;
    for (const auto &sourceId : sourceIds) {
        auto *source = find(sourceId);
        if (sourceId == targetId || !uniqueSources.insert(sourceId).second ||
            !source || !source->storage || locked(sourceId))
            throw std::runtime_error("Consolidation unavailable");
        // AGENT-GUARD: removing an aliased collection must not silently
        // invalidate a client-facing alias. Explicit consolidation only admits
        // unaliased imported wallets; the automatic merge repoints every alias
        // at the target before retiring the source (ADR-0467).
        if (!merge)
            for (auto alias = aliases_.cbegin(); alias != aliases_.cend(); ++alias)
                if (alias.value() == sourceId)
                    throw std::runtime_error("Consolidation unavailable");
        // A failed index build reports no IDs. Treating that as an empty
        // collection would retire the only encrypted copy of its items.
        const auto sourceItems = source->storage->search({});
        if (!sourceItems.authenticated)
            throw std::runtime_error("Consolidation unavailable");
        for (const auto &itemId : sourceItems.ids) {
            const auto *item = source->storage->item(itemId);
            if (!item)
                throw std::runtime_error("Consolidation unavailable");
            ++sourceItemCount;
            if (merge) { mergeItems.push_back(item); continue; }
            const auto [found, inserted] = uniqueItems.emplace(itemId, item);
            if (!inserted && !identical(*found->second, *item))
                throw std::runtime_error("Consolidation conflict");
        }
    }

    auto additions = merge ? planMerge(*target->storage, mergeItems)
                           : planExplicit(*target->storage, uniqueItems);
    // AGENT-CONTRACT: the optional callback runs after every refusal check and
    // before the first mutation. The automatic merge writes its encrypted
    // backup here; a throw leaves target, sources and catalog untouched.
    if (beforeCommit) beforeCommit();

    if (!additions.empty()) {
        // AGENT-CONTRACT: insertion is one durable encrypted-file commit.
        // Every source remains visible until it succeeds; a crash during
        // later catalog retirement can be retried by exact item identity.
        const auto result = target->storage->insertBatchAndSave(std::move(additions));
        if (result == StoreError::DurabilityUnknown)
            throw PersistenceError();
        if (result != StoreError::None)
            throw std::runtime_error("Consolidation unavailable");
        target->modified = static_cast<quint64>(QDateTime::currentSecsSinceEpoch());
        persistCatalog();
    }
    if (merge)
        for (auto alias = aliases_.begin(); alias != aliases_.end(); ++alias)
            if (uniqueSources.contains(alias.value())) alias.value() = targetId;
    for (const auto &sourceId : sourceIds)
        remove(sourceId); // The first catalog write also publishes moved aliases.
    return sourceItemCount;
}

QStringList CollectionRepository::mergeUnlocked() {
    const auto targetId = alias("default");
    auto *target = find(targetId);
    if (!target || !target->storage || locked(targetId)) return {};
    QStringList sources;
    for (const auto &[id, collection] : collections_)
        if (id != targetId && collection->storage && !locked(id) && sources.size() < 63)
            sources.append(id);
    if (sources.isEmpty()) return {};
    // A merge refused for capacity stays refused until one of these files changes, so
    // repeated unlock events do not re-plan it (or log) for nothing.
    QString signature = targetId + QLatin1Char('=') + files_.fingerprint(targetId + ".qkr");
    for (const auto &id : sources) signature += QLatin1Char(';') + id + QLatin1Char('=') + files_.fingerprint(id + ".qkr");
    const auto key = signature;
    if (refusedMerges_.contains(key)) return {};
    try {
        consolidate(targetId, sources, ConsolidationPolicy::Merge, [this, &sources, &targetId] {
            // AGENT-GUARD: no backup, no merge (ADR-0467). The snapshot holds every source,
            // the target as it was before the merge, and the catalog.
            QStringList backedUp = sources;
            backedUp.append(targetId);
            writeKeyringBackup(backupRoot_, files_, backedUp);
        });
    } catch (const MergeRefused &) {
        refusedMerges_.insert(key);
        throw;
    }
    return sources;
}
}

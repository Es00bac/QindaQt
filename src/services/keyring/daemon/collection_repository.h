// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "private_directory.h"
#include "wire_types.h"
#include <qindaqt/services/keyring/collection_store.h>
#include <qindaqt/services/keyring/collection_import.h>
#include <QElapsedTimer>
#include <map>
#include <set>
#include <stdexcept>
namespace qindaqt::keyring::service {
// Explicit: ADR-0346, conflicting item IDs and aliased sources are refused.
// Merge: ADR-0467, clashing IDs get fresh IDs, identical items (label,
// attributes, secret) are recognised across IDs and source aliases move to the target.
enum class ConsolidationPolicy { Explicit, Merge };
// Rejected means the store authenticated nothing for this password. Pacing,
// empty/oversized input and unreadable files are Unavailable, never Rejected.
enum class UnlockResult { Unlocked, Rejected, Unavailable };
// A merge refused for a reason that cannot change until a collection does (the combined
// keyring would exceed the item or plaintext limit). Unlike a backup I/O failure, it is
// remembered for the daemon's lifetime so unlock events do not re-plan it.
struct MergeRefused final : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct Collection {
    QString id, label, importKind, importSourceId;
    quint64 created = 0, modified = 0;
    std::unique_ptr<CollectionStore> storage;
    std::map<std::string, Item> volatileItems;
    bool volatileLocked = false;
};
// Thread-confined sole writer. Returned views are borrowed until mutation,
// lock/load or destruction, never across an event-loop boundary. Password
// spans are borrowed only for each call; successful writes mean durable save.
// Ordinary sanitized errors reject; PersistenceError requires broker exit/reload.
class CollectionRepository final {
public:
    // backupRoot is where automatic merges write encrypted backups; an empty
    // root disables automatic merging (no backup, no merge).
    explicit CollectionRepository(QString directory, QString backupRoot = {});
    QStringList names() const;
    Collection *find(const QString &id);
    bool locked(const QString &id) const;
    SearchResult search(const QString &id, const Attributes &query) const;
    const Item *item(const QString &id, const QString &itemId) const;
    QString create(QString label, QString alias, std::span<const unsigned char> password);
    bool unlock(const QString &id, std::span<const unsigned char> password);
    UnlockResult tryUnlock(const QString &id, std::span<const unsigned char> password);
    // True when a KDF-backed call would not be refused by the 500 ms pacing gap.
    bool kdfReady() const;
    // Persistent (encrypted, file-backed) collections; the volatile session is not counted.
    std::size_t persistentCount() const;
    bool rekey(const QString &id, std::span<const unsigned char> password);
    void lock(const QString &id);
    bool put(const QString &id, Item item);
    bool erase(const QString &id, const QString &itemId);
    void remove(const QString &id);
    // Copy first under the resident sole-writer lease, then retire unlocked
    // source collections. A failed copy leaves every source intact; an
    // interrupted retirement can be retried without duplicating item IDs.
    // beforeCommit runs after all refusal checks and before the first mutation;
    // a throw aborts with nothing changed (the merge's backup hook).
    unsigned int consolidate(const QString &targetId, const QStringList &sourceIds,
                             ConsolidationPolicy policy = ConsolidationPolicy::Explicit,
                             const std::function<void()> &beforeCommit = {});
    // ADR-0467: when the default-aliased collection and any other persistent
    // collection are all unlocked, write the encrypted backup and merge the
    // others into the default. Returns the retired source IDs (empty when
    // nothing was eligible). Throws std::runtime_error when the backup or merge
    // is refused (nothing merged; MergeRefused when it can never fit) and PersistenceError
    // when durability is unknown. The backup holds the sources, the target and the catalog.
    QStringList mergeUnlocked();
    QString alias(const QString &name) const;
    void setAlias(const QString &name, const QString &id);
    CollectionImportReceipt importCollections(CollectionImportBatch,CollectionImportPasswords &,const std::function<bool()> &,KdfParameters,const std::function<void()> &);
    void setLabel(const QString &id, const QString &label);
private:
    void loadCatalog();
    QByteArray catalogBytes() const;
    void persistCatalog();
    bool kdfAllowed();
    QString directory_, backupRoot_;
    PrivateDirectory files_;
    std::map<QString, std::unique_ptr<Collection>> collections_;
    QMap<QString, QString> aliases_;
    QElapsedTimer kdfClock_;
    bool importHealthy_=true;
    std::set<QString> refusedMerges_; // Content fingerprints of merges that cannot fit.
};
Attributes attributes(const StringMap &wire);
StringMap attributes(const Attributes &stored);
SecureBuffer copySecret(const SecureBuffer &source);
bool validName(const QString &id);
}

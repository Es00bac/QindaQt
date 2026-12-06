// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_backup.h"
#include <stdexcept>
#include <unistd.h>

namespace qindaqt::keyring::service {
namespace {
// Matches CollectionStore's file bound (format_p.h MaxFile) and the catalog bound.
constexpr int MaxCollectionFile = 8 * 1024 * 1024;
constexpr int MaxCatalog = 131072;
[[noreturn]] void fail() { throw std::runtime_error("Keyring backup unavailable"); }
void copyInto(PrivateDirectory &destination, const QString &name, const QByteArray &bytes) {
    if (bytes.isEmpty()) fail(); // read() reports a missing file as empty.
    if (destination.replaceForImport(name, bytes, {}) != StoreError::None) fail();
}
}

QString writeKeyringBackup(const QString &backupRoot, const PrivateDirectory &storage,
                           const QStringList &collectionIds, const QDateTime &utcNow) {
    if (backupRoot.isEmpty() || collectionIds.isEmpty()) fail();
    try {
        PrivateDirectory root(backupRoot, false);
        const auto stamp = utcNow.toUTC().toString(QStringLiteral("yyyyMMdd'T'HHmmss'Z'"));
        QString name = stamp;
        bool created = false;
        for (int attempt = 1; attempt <= 64 && !created; ++attempt) {
            try { root.createChild(name); created = true; }
            catch (const std::runtime_error &) { name = stamp + QLatin1Char('-') + QString::number(attempt); }
        }
        if (!created) fail();
        const auto directory = backupRoot + QLatin1Char('/') + name;
        PrivateDirectory snapshot(directory, false);
        for (const auto &id : collectionIds) copyInto(snapshot, id + ".qkr", storage.read(id + ".qkr", MaxCollectionFile));
        copyInto(snapshot, QStringLiteral("catalog.json"), storage.read(QStringLiteral("catalog.json"), MaxCatalog));
        if (fsync(snapshot.descriptor()) != 0 || fsync(root.descriptor()) != 0) fail();
        return directory;
    } catch (const std::runtime_error &) {
        fail(); // Includes PersistenceError, which must not end the daemon here.
    }
}
}

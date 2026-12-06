// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_backup.h"
#include <QDir>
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
// True when an existing snapshot already holds exactly these bytes for every file, so a
// repeated attempt (a merge that keeps being refused or retried) adds nothing new.
bool snapshotHolds(const QString &directory, const PrivateDirectory &storage, const QStringList &files) {
    try {
        const PrivateDirectory snapshot(directory, false);
        for (const auto &name : files) {
            const auto current = storage.read(name, name.endsWith(QStringLiteral(".json")) ? MaxCatalog : MaxCollectionFile);
            if (current.isEmpty() || current != snapshot.read(name, MaxCollectionFile)) return false;
        }
        return true;
    } catch (const std::runtime_error &) { return false; }
}
}

QString writeKeyringBackup(const QString &backupRoot, const PrivateDirectory &storage,
                           const QStringList &collectionIds, const QDateTime &utcNow) {
    if (backupRoot.isEmpty() || collectionIds.isEmpty()) fail();
    try {
        PrivateDirectory root(backupRoot, false);
        QStringList files;
        for (const auto &id : collectionIds) files.append(id + ".qkr");
        files.append(QStringLiteral("catalog.json"));
        // Timestamps sort lexically (and "-N" collision suffixes follow their stamp), so the
        // last entry is the newest snapshot.
        const auto existing = QDir(backupRoot).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        if (!existing.isEmpty()) {
            const auto newest = backupRoot + QLatin1Char('/') + existing.last();
            if (snapshotHolds(newest, storage, files)) return newest;
        }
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

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QString>
#include <QStringList>
#include <QByteArray>
#include <stdexcept>
#include <functional>
#include <qindaqt/services/keyring/collection_store.h>
namespace qindaqt::keyring::service {
struct PersistenceError : std::runtime_error {
    PersistenceError() : std::runtime_error("Persistence not acknowledged") {}
};
// Owns a no-follow private directory descriptor plus exclusive writer flock.
// Files opened relative to pinned directory; no environment or actual user paths.
class PrivateDirectory final {
public:
    // takeWriterLock=false opens a directory that has no sole-writer lease, such
    // as a backup tree; it still creates missing 0700 components and requires
    // the final directory to be euid-owned, 0700 and symlink-free.
    explicit PrivateDirectory(const QString &absolutePath, bool takeWriterLock = true);
    ~PrivateDirectory();
    PrivateDirectory(const PrivateDirectory &) = delete;
    QStringList collections() const;
    QByteArray read(const QString &name, int maximum) const;
    void replace(const QString &name, const QByteArray &bytes);
    // Import needs to distinguish the durable catalog publication point. The
    // borrowed cancellation gate is readonly/non-reentrant; ordinary callers
    // keep replace(), which maps any uncertainty to PersistenceError.
    StoreError replaceForImport(const QString &name,const QByteArray &bytes,const std::function<bool()> &beforeRename);
    void remove(const QString &name);
    // Exclusively creates one 0700 child directory and fsyncs this directory.
    // Throws std::runtime_error when the name exists or creation is uncertain.
    void createChild(const QString &name);
    // Identity of a file's current content as seen by the sole writer: inode, mtime and
    // size. Every save renames a fresh file over the old one, so any change alters it.
    // Empty when the file is missing or not a safe regular file.
    QString fingerprint(const QString &name) const;
    int descriptor() const { return directory_; }
private:
    int directory_ = -1, lock_ = -1;
};
}

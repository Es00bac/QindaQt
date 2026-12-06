// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "private_directory.h"
#include <QDateTime>
#include <QString>
#include <QStringList>

namespace qindaqt::keyring::service {
// Writes an encrypted-file backup of the named collections and the public
// catalog before an automatic merge retires them (ADR-0467).
//
// Layout: <backupRoot>/<UTC yyyyMMddTHHmmssZ[-N]>/{<id>.qkr..., catalog.json}.
// Directories are 0700 and files 0600, all created through PrivateDirectory
// (no-follow, euid-owned), every file and directory fsynced. The files are the
// collections' own encrypted bytes: no key, password or plaintext is written.
//
// AGENT-GUARD: any failure throws std::runtime_error and the caller MUST NOT
// merge. A partial directory may remain; it holds only encrypted bytes and is
// never read back by the daemon. Pruning old backups is a manual operation.
// Returns the absolute directory that was written.
QString writeKeyringBackup(const QString &backupRoot, const PrivateDirectory &storage,
                           const QStringList &collectionIds,
                           const QDateTime &utcNow = QDateTime::currentDateTimeUtc());
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QCompleter>
#include <QString>
// Location-field helpers: path interpretation, directory completion and the
// New folder action. Filesystem policy for typed text lives here; the dialog
// still decides what to do with the result via its guarded navigate().
namespace ChooserLocation {
// Expands a leading "~" / "~/" to `home`, resolves a relative path against
// `folder`, and cleans the result. Empty input yields an empty string.
// "~user" is not supported and is treated as a relative name.
QString resolve(const QString &typed, const QString &folder, const QString &home);
// Validates a new directory name: non-empty, no '/', no NUL, not "." / "..",
// at most 255 bytes. Returns an empty string when acceptable, else a message.
QString validateFolderName(const QString &name);
// Creates `name` inside `parent` (mkdir, never recursive, never follows a
// typed path). On success returns the created path in `created`; on failure
// returns the error message and leaves `created` empty.
QString createFolder(const QString &parent, const QString &name, QString *created);
// Directory-only completer over its own QFileSystemModel; understands "~".
QCompleter *makeDirectoryCompleter(QObject *parent);
}

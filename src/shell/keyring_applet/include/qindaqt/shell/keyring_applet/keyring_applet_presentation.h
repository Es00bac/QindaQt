// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_applet_types.h>

namespace QindaQt::Shell::KeyringApplet {

// Projects a KeyringStatus onto its presentation (docs/wiki/shell/keyring-applet.md).
// Pure and deterministic: no clock, no I/O, no secret material in or out.
[[nodiscard]] KeyringAppletModel projectKeyringApplet(const KeyringStatus &status);

} // namespace QindaQt::Shell::KeyringApplet

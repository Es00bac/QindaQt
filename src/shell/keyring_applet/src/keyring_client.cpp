// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/shell/keyring_applet/keyring_client.h>

namespace QindaQt::Shell::KeyringApplet {

// AGENT-NOTE: out of line on purpose. The header is a Q_OBJECT; anchoring the
// destructor here gives the class one translation unit for its vtable and
// keeps AUTOMOC's header/source pairing explicit.
KeyringClient::~KeyringClient() = default;

} // namespace QindaQt::Shell::KeyringApplet

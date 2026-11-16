// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>

#include <memory>

class QDBusConnection;

namespace QindaQt::Services::SettingsClient {
class SettingsClient;
class QtSettingsTransport;
} // namespace QindaQt::Services::SettingsClient

namespace QindaQt::AppAppearance {

// Confirmed `appearance.density` (ADR-0456) on its OWN purpose-scoped
// SettingsClient.
//
// AGENT-CONTRACT: Settings1 rejects a whole scoped snapshot when any requested
// key is unknown to the running service. `appearance.density` is newer than
// the theme/font keys, so it must never join another consumer's scope: an
// older running service then costs only density (this object keeps the
// standard value), never theme or fonts. Do not add other keys here.
//
// Ownership: constructed with a borrowed client (tests, hosts that already
// own a transport) or with a D-Bus connection, in which case it owns the
// transport and client and starts them. GUI-thread confined. Owner loss and
// malformed values retain the last confirmed density; the initial value is
// "standard", which reproduces the pre-density layout exactly.
class DensityPreference final : public QObject {
  Q_OBJECT
public:
  static constexpr auto Key = "appearance.density";

  // Borrowed client; it must be scoped to exactly {Key} and outlive this.
  explicit DensityPreference(Services::SettingsClient::SettingsClient &client,
                             QObject *parent = nullptr);
  // Owns a session transport and client scoped to {Key} and starts them.
  explicit DensityPreference(const QDBusConnection &connection,
                             QObject *parent = nullptr);
  ~DensityPreference() override;

  [[nodiscard]] static QStringList scopedKeys();
  [[nodiscard]] const QString &densityId() const noexcept { return m_density; }

Q_SIGNALS:
  void densityChanged(const QString &densityId);

private:
  void applySnapshot();

  std::unique_ptr<Services::SettingsClient::QtSettingsTransport> m_transport;
  std::unique_ptr<Services::SettingsClient::SettingsClient> m_ownedClient;
  Services::SettingsClient::SettingsClient *m_client = nullptr;
  QString m_density;
};

} // namespace QindaQt::AppAppearance

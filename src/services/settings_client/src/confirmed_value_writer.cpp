// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/services/settings_client/confirmed_value_writer.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/settings_protocol/settings_wire_contract.h>
#include <QTimer>
namespace QindaQt::Services::SettingsClient {
class ConfirmedValueWriter::Private {
public:
  explicit Private(SettingsClient &c) : client(c) { deadline.setSingleShot(true); deadline.setInterval(4000); }
  SettingsClient &client;
  QTimer deadline;
  QString owner, epoch, key, error;
  QVariant value;
  quint64 sequence = 0, dispatchedSequence = 0, revisionFloor = 0;
  bool busy = false, readback = false, confirmed = false;
};
ConfirmedValueWriter::ConfirmedValueWriter(SettingsClient &client, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>(client)) {
  const auto fail = [this](const QString &error) {
    if (!d->busy) return;
    d->busy = d->readback = d->confirmed = false;
    d->deadline.stop(); d->error = error.left(512); Q_EMIT changed();
  };
  connect(&d->deadline, &QTimer::timeout, this, [fail] {
    fail(tr("The save could not be confirmed. Refresh settings before trying again."));
  });
  connect(&client, &SettingsClient::commitUncertain, this, fail);
  connect(&client, &SettingsClient::ownerChanged, this, [fail] {
    fail(tr("The settings owner changed before the save was confirmed."));
  });
  connect(&client, &SettingsClient::stateChanged, this, [this, fail] {
    if (d->busy && (d->client.currentOwner() != d->owner || d->client.state() == ClientState::Unavailable ||
                   d->client.state() == ClientState::Degraded))
      fail(tr("Settings became unavailable before the save was confirmed."));
    Q_EMIT changed();
  });
  const auto reconcile = [this, fail] {
    if (!d->busy || !d->readback) return;
    const auto &snapshot = d->client.snapshot();
    if (!snapshot || snapshot->owner != d->owner || snapshot->epoch != d->epoch ||
        d->client.currentOwner() != d->owner) {
      fail(tr("The save belongs to a retired settings owner.")); return;
    }
    if (d->client.state() != ClientState::Ready || d->sequence <= d->dispatchedSequence ||
        snapshot->revision < d->revisionFloor) return;
    d->busy = d->readback = false; d->deadline.stop();
    d->confirmed = snapshot->values.value(d->key) == d->value;
    d->error = d->confirmed ? QString{} : tr("The saved value differs from the requested value.");
    Q_EMIT changed();
  };
  connect(&client, &SettingsClient::snapshotChanged, this, [this, reconcile] { ++d->sequence; reconcile(); });
  connect(&client, &SettingsClient::commitFinished, this, [this, fail, reconcile](const CommitOutcome &outcome) {
    if (!d->busy || d->readback) return;
    if (outcome.status != SettingsProtocol::SettingsWireStatus::Applied) {
      fail(outcome.message.isEmpty() ? SettingsProtocol::settingsWireStatusName(outcome.status) : outcome.message); return;
    }
    d->revisionFloor = outcome.revisionAfter; d->readback = true;
    d->deadline.start(); reconcile(); Q_EMIT changed();
  });
  connect(&client, &SettingsClient::writeAdmissionChanged, this, &ConfirmedValueWriter::changed);
}
ConfirmedValueWriter::~ConfirmedValueWriter() = default;
bool ConfirmedValueWriter::write(const QString &key, const QVariant &value) {
  if (d->busy || !d->client.canSetUserValue(key) || !d->client.snapshot()) return false;
  d->key = key; d->value = value; d->owner = d->client.currentOwner();
  d->epoch = d->client.snapshot()->epoch; d->dispatchedSequence = d->sequence;
  d->readback = d->confirmed = false; d->busy = true; d->error.clear();
  QString error;
  if (!d->client.setUserValue(key, value, &error)) {
    d->busy = false; d->error = error.left(512); Q_EMIT changed(); return false;
  }
  Q_EMIT changed(); return true;
}
bool ConfirmedValueWriter::busy() const { return d->busy; }
bool ConfirmedValueWriter::confirmed() const { return d->confirmed; }
QString ConfirmedValueWriter::error() const { return d->error; }
}

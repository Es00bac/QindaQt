// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/services/power_client/idle_consumer_registrar.h>
#include <qindaqt/services/power_client/qt_power_transport.h>
#include <QTimer>
namespace QindaQt::Tests {
// The private Session1/Sleep1/ScreenPower1 actor stands in for constructed
// consumers. Register them from that actor's actual bus identity, exactly as
// production must. No machine idle/sleep/display behavior runs in this fixture.
class IdleFixtureConsumers final : public QObject {
public:
  explicit IdleFixtureConsumers(const QDBusConnection &supervisor)
      : transport(supervisor), power(&transport), registrar(supervisor, power) {
    retry.setSingleShot(true); retry.setInterval(200);
    connect(&retry, &QTimer::timeout, this, [this] { attempt(); });
    connect(&power, &Power::PowerClient::snapshotChanged, this, [this] { attempt(); });
    connect(&registrar, &Power::IdleConsumerRegistrar::requestFinished, this,
        [this](quint64 token, bool transportOk, bool accepted) {
      if (token != request) return;
      request = 0; registered = transportOk && accepted;
      if (!registered) retry.start();
    });
    connect(&power, &Power::PowerClient::idleInhibitorStateChanged, this, [this] {
      if (registered && (!power.hasIdleInhibitorState() || power.supportedIdleInhibitorScopes().toInt() != 7)) {
        registered = false; retry.start();
      }
    });
    power.start();
  }
  ~IdleFixtureConsumers() override { registrar.cancel(); power.stop(); }
private:
  void attempt() {
    if (request || registered || !power.hasSnapshot()) return;
    request = registrar.declareConsumers(Power::IdleInhibitorScope::AutomaticLock |
        Power::IdleInhibitorScope::DisplayOff | Power::IdleInhibitorScope::IdleSuspend);
    if (!request) retry.start();
  }
  Power::QtPowerTransport transport;
  Power::PowerClient power;
  Power::IdleConsumerRegistrar registrar;
  QTimer retry;
  quint64 request = 0;
  bool registered = false;
};
}

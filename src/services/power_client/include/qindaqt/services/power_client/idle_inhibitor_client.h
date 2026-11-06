// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <functional>
#include <memory>
namespace QindaQt::Power {
class PowerTransport;
// AGENT-CONTRACT: shared automatic-idle lease client for the portal and
// ScreenSaver facade. Borrows a same-thread dedicated transport and admission
// callback that outlive it; starts/stops that transport. A token is nonzero,
// caller-owned and unique until cancellation. Complete lock/display/sleep
// consumption is required. No mutation replay after owner loss. Cancellation
// releases only the original handle, including a late successful acquisition.
class IdleInhibitorClient final : public QObject {
  Q_OBJECT
public:
  IdleInhibitorClient(PowerTransport &, std::function<bool()> admission,
                      QObject *parent = nullptr);
  ~IdleInhibitorClient() override;
  void acquire(quint64 token, const QString &application, const QString &reason);
  void cancel(quint64 token);
  void revoke();
Q_SIGNALS:
  void acquired(quint64 token, bool success);
  void revoked();
private:
  class Private;
  std::unique_ptr<Private> d;
};
}

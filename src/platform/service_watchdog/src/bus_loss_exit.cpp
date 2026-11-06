// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/platform/service_watchdog/bus_loss_exit.h"

#include <QCoreApplication>
#include <QLoggingCategory>

#include <utility>

namespace QindaQt::Platform::ServiceWatchdog {
namespace {

Q_LOGGING_CATEGORY(BUS_LOSS_EXIT, "qindaqt.service-bus-loss")

class BusLossGuard final : public QObject {
    Q_OBJECT

public:
    BusLossGuard(std::function<void(int)> exitAction, QObject *parent)
        : QObject(parent)
        , m_exitAction(exitAction ? std::move(exitAction)
                                  : std::function<void(int)>(
                                        [](int status) { QCoreApplication::exit(status); }))
    {
    }

public Q_SLOTS:
    void onDisconnected()
    {
        if (m_fired) {
            return;
        }
        m_fired = true;
        qCCritical(BUS_LOSS_EXIT).nospace()
            << "session bus lost; exiting with status " << BusLostExitStatus
            << " so the service manager starts a fresh process";
        m_exitAction(BusLostExitStatus);
    }

private:
    std::function<void(int)> m_exitAction;
    bool m_fired = false;
};

} // namespace

bool exitOnBusLoss(QObject *context, const QDBusConnection &bus,
                   std::function<void(int)> exitAction)
{
    auto *guard = new BusLossGuard(std::move(exitAction), context);
    // The slot form is the only one QDBusConnection::connect offers.
    QDBusConnection connection = bus;
    if (!connection.connect(QString{}, QStringLiteral("/org/freedesktop/DBus/Local"),
                            QStringLiteral("org.freedesktop.DBus.Local"),
                            QStringLiteral("Disconnected"), guard,
                            SLOT(onDisconnected()))) {
        delete guard;
        return false;
    }
    return true;
}

} // namespace QindaQt::Platform::ServiceWatchdog

#include "bus_loss_exit.moc"

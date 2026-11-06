// SPDX-License-Identifier: GPL-3.0-or-later

#include <qindaqt/services/bluetooth_bluez_adapter/bluez_adapter_backend.h>
#include <qindaqt/services/bluetooth_bluez_adapter/bluez_backend_mode.h>
#include <qindaqt/services/bluetooth_model/deterministic_backend_factory.h>
#include <qindaqt/services/bluetooth_service/resident_bluetooth_service.h>
#include <qindaqt/services/bluetooth_radio_helper/qt_radio_power_port.h>
#include <qindaqt/services/bluetooth_radio_helper/radio_service_session.h>
#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>

#include <QtCore/QCoreApplication>
#include <QtCore/QLoggingCategory>
#include <QtDBus/QDBusConnection>

#include <memory>
#include <utility>

using namespace QindaQt::Bluetooth;

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("qindaqt-bluetooth-service"));
    QCoreApplication::setApplicationVersion(QStringLiteral(QINDAQT_VERSION));
    QCoreApplication::setOrganizationDomain(QStringLiteral("qindaqt.org"));

    const QString constructingAddress = qEnvironmentVariable("DBUS_STARTER_BUS_TYPE") == QLatin1String("session")
        && !qEnvironmentVariableIsEmpty("DBUS_STARTER_ADDRESS")
        ? qEnvironmentVariable("DBUS_STARTER_ADDRESS") : qEnvironmentVariable("DBUS_SESSION_BUS_ADDRESS");
    QindaQt::BluetoothRadio::RadioServiceSession radioSession(constructingAddress);
    if (!radioSession.prepared() && !radioSession.legacyStartupAllowed()) {
        qCritical("Bluetooth1 constructing bus incarnation could not be preserved");
        return 1;
    }
    // Optional helper preparation before selecting a peer cannot prevent legacy
    // inventory/device operations. An admitted peer loss never takes this path.
    QDBusConnection sessionConnection = radioSession.prepared()
        ? radioSession.authorityConnection() : QDBusConnection::sessionBus();
    // AGENT-GUARD: This activated process belongs to exactly the bus that
    // constructed it. Bus replacement must terminate the process; reconnecting
    // would expose stale backend/epoch state under a new authority lineage.
    if (!sessionConnection.connect(
            QString{}, QStringLiteral("/org/freedesktop/DBus/Local"),
            QStringLiteral("org.freedesktop.DBus.Local"),
            QStringLiteral("Disconnected"), &application, SLOT(quit()))) {
        qCritical("Bluetooth1 could not bind constructing-bus lifetime");
        return 1;
    }

    // AGENT-CONTRACT: Backend selection is explicit and fails closed to
    // production (ADR-0057): only the exact value "deterministic" selects the
    // B0 empty backend. Production consumes org.bluez on the system bus
    // through an injected connection and tolerates BlueZ absence at startup.
    const QString requestedBackend = qEnvironmentVariable("QINDAQT_BLUETOOTH_BACKEND");
    auto radio = radioSession.prepared()
        ? std::make_unique<QindaQt::BluetoothRadio::QtRadioPowerPort>(radioSession)
        : std::make_unique<QindaQt::BluetoothRadio::QtRadioPowerPort>(sessionConnection);
    std::unique_ptr<AdapterBackend> backend;
    if (resolveBluetoothBackendMode(requestedBackend)
        == BluetoothBackendMode::Deterministic) {
        backend = makeDeterministicAdapterBackend();
    } else {
        backend = std::make_unique<BluezAdapterBackend>(
            QDBusConnection::systemBus(), radio.get());
    }
    ResidentBluetoothService service(std::move(backend), sessionConnection);
    const ServiceStartStatus status = service.start();
    // AGENT-GUARD: NameAlreadyOwned means a live sibling already provides
    // Bluetooth1 -- not a failure of this process. Exiting nonzero here
    // would have systemd's Restart=on-failure retry a start that can only
    // ever fail the same way again while the sibling lives, looping until
    // StartLimitBurst; exit 0 lets the unit settle once, with the reason on
    // the record.
    if (status == ServiceStartStatus::NameAlreadyOwned) {
        qInfo("Bluetooth1 startup stopped: org.qindaqt.Bluetooth1 is already "
              "owned by a live sibling process");
        return 0;
    }
    if (status != ServiceStartStatus::Started) {
        qCritical("Bluetooth1 startup failed with status %u",
                  static_cast<unsigned int>(status));
        return 1;
    }

    QObject::connect(&application, &QCoreApplication::aboutToQuit, &service,
                     &ResidentBluetoothService::stop);
    // AGENT-CONTRACT (ADR-0445): with WatchdogSec= in this service's unit,
    // systemd restarts the service when this event loop stops pinging, so a
    // hung main thread ends in a restart instead of a silent dead service.
    // Inert without systemd's watchdog contract (activation without a unit,
    // tests). Keep it on the thread that serves the D-Bus requests.
    QindaQt::Platform::ServiceWatchdog::SystemdWatchdog::engage(&application);
    return QCoreApplication::exec();
}

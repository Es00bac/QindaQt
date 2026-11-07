// SPDX-License-Identifier: GPL-3.0-or-later

#include <qindaqt/services/power_service/adapters/upower_battery_collaborator.h>

#include "upower_device_decoder_p.h"
#include "peripheral_decoder_p.h"
#include <QtCore/QPointer>
#include "upstream_dbus_util.h"

#include <QtCore/QHash>
#include <QtCore/QTimer>
#include <QtCore/QVariantMap>
#include <QtDBus/QDBusArgument>
#include <QtDBus/QDBusConnectionInterface>
#include <QtDBus/QDBusMessage>
#include <QtDBus/QDBusPendingCallWatcher>
#include <QtDBus/QDBusPendingReply>
#include <QtDBus/QDBusReply>
#include <QtDBus/QDBusServiceWatcher>

#include <algorithm>

namespace QindaQt::Power::Upstream {
namespace {

constexpr char kService[] = "org.freedesktop.UPower";
constexpr int kStartupCallTimeoutMs = 3000;
constexpr int kRefreshWindowMs = 300;
constexpr char kRootPath[] = "/org/freedesktop/UPower";
constexpr char kRootInterface[] = "org.freedesktop.UPower";
constexpr char kDeviceInterface[] = "org.freedesktop.UPower.Device";
constexpr char kPropertiesInterface[] = "org.freedesktop.DBus.Properties";

} // namespace

struct UpowerBatteryCollaborator::RefreshCycle {
    quint64 generation = 0;
    quint64 serial = 0;
    QString owner;
    QHash<QString, UpowerDeviceTruth> devices;
    QHash<QString, PeripheralBattery> peripherals;
    quint32 omittedPeripherals = 0;
    bool serviceReady = false;
    bool enumerationReady = false;
    bool onBattery = false;
    bool failed = false;
    qsizetype pendingDevices = 0;
};

UpowerBatteryCollaborator::UpowerBatteryCollaborator(
    const QDBusConnection &upstreamConnection, QObject *parent)
    : BatteryCollaborator(parent)
    , m_connection(upstreamConnection)
{
    m_refreshWindow.setSingleShot(true);
    m_refreshWindow.setInterval(kRefreshWindowMs);
    connect(&m_refreshWindow, &QTimer::timeout, this,
            &UpowerBatteryCollaborator::onRefreshWindowElapsed);
}

UpowerBatteryCollaborator::~UpowerBatteryCollaborator()
{
    stop();
}

quint64 UpowerBatteryCollaborator::start()
{
    if (++m_nextGeneration == 0) {
        ++m_nextGeneration;
    }
    m_generation = m_nextGeneration;
    m_running = true;
    m_refresh.reset();
    m_activeOwner.clear();
    m_lastOwner.clear();
    m_epochAdvancedForLoss = false;
    resetRefreshThrottle();

    if (!m_connection.isConnected()) {
        scheduleUnavailable(m_generation, QStringLiteral("upower-bus-unavailable"));
        return m_generation;
    }
    if (m_watcher == nullptr) {
        m_watcher = new QDBusServiceWatcher(
            QString::fromLatin1(kService), m_connection,
            QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
                &UpowerBatteryCollaborator::onUpowerOwnerChanged);
    }
    if (!m_signalsSubscribed && !subscribeServiceSignals()) {
        scheduleUnavailable(m_generation, QStringLiteral("upower-unavailable"));
        return m_generation;
    }
    m_signalsSubscribed = true;
    beginRefresh();
    return m_generation;
}

void UpowerBatteryCollaborator::stop()
{
    m_running = false;
    m_refresh.reset();
    m_activeOwner.clear();
    resetRefreshThrottle();
}

void UpowerBatteryCollaborator::submitSetKeyboardBrightness(
    const quint64 operationId, const Handle &device, const quint32 value)
{
    Q_UNUSED(device)
    Q_UNUSED(value)
    Q_EMIT operationFinished(
        m_generation, operationId,
        CollaboratorOutcome{.status = CollaboratorStatus::Unsupported,
                            .reasonCode =
                                QStringLiteral("keyboard-backlight-unsupported"),
                            .diagnostic = {}});
}

void UpowerBatteryCollaborator::submitSetInternalBrightness(
    const quint64 operationId, const Handle &device, const quint32 value)
{
    Q_UNUSED(device)
    Q_UNUSED(value)
    // Internal panels are sysfs truth; production composition routes them to
    // SysfsBacklightSource and never here. Completion stays asynchronous per
    // the BatteryCollaborator seam contract.
    const quint64 generation = m_generation;
    QMetaObject::invokeMethod(
        this,
        [this, generation, operationId] {
            Q_EMIT operationFinished(
                generation, operationId,
                CollaboratorOutcome{.status = CollaboratorStatus::Unsupported,
                                    .reasonCode =
                                        QStringLiteral("internal-backlight-unsupported"),
                                    .diagnostic = {}});
        },
        Qt::QueuedConnection);
}

bool UpowerBatteryCollaborator::runningGeneration(const quint64 generation) const
{
    return m_running && generation != 0 && generation == m_generation;
}

void UpowerBatteryCollaborator::scheduleUnavailable(
    const quint64 generation, const QString &reasonCode)
{
    QTimer::singleShot(0, this, [this, generation, reasonCode]() {
        if (runningGeneration(generation)) {
            Q_EMIT statusUnavailable(generation, reasonCode);
        }
    });
}

bool UpowerBatteryCollaborator::subscribeServiceSignals()
{
    const QString service = QString::fromLatin1(kService);
    const bool added = m_connection.connect(
        service, QString::fromLatin1(kRootPath), QString::fromLatin1(kRootInterface),
        QStringLiteral("DeviceAdded"), this, SLOT(onDeviceAdded(QDBusObjectPath)));
    const bool removed = m_connection.connect(
        service, QString::fromLatin1(kRootPath), QString::fromLatin1(kRootInterface),
        QStringLiteral("DeviceRemoved"), this,
        SLOT(onDeviceRemoved(QDBusObjectPath)));
    const bool properties = m_connection.connect(
        service, QString(), QString::fromLatin1(kPropertiesInterface),
        QStringLiteral("PropertiesChanged"), this,
        SLOT(onAnyPropertiesChanged(QDBusMessage)));
    return added && removed && properties;
}

void UpowerBatteryCollaborator::beginRefresh()
{
    if (!m_running) {
        return;
    }
    if (++m_nextRefresh == 0) {
        ++m_nextRefresh;
    }
    auto cycle = std::make_shared<RefreshCycle>();
    cycle->generation = m_generation;
    cycle->serial = m_nextRefresh;
    m_refresh = cycle;
    resolveOwner(cycle, true);
}

void UpowerBatteryCollaborator::resetRefreshThrottle()
{
    m_refreshWindow.stop();
    m_refreshPending = false;
    m_lastFacts.reset();
    m_lastPeripherals.reset();
}

void UpowerBatteryCollaborator::requestRefresh()
{
    if (!m_running) {
        return;
    }
    if (m_refreshWindow.isActive()) {
        m_refreshPending = true;
        return;
    }
    m_refreshWindow.start();
    beginRefresh();
}

void UpowerBatteryCollaborator::onRefreshWindowElapsed()
{
    if (m_refreshPending && m_running) {
        m_refreshPending = false;
        m_refreshWindow.start();
        beginRefresh();
    }
}

void UpowerBatteryCollaborator::resolveOwner(
    const std::shared_ptr<RefreshCycle> &cycle, const bool allowActivation)
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    call.setArguments({QString::fromLatin1(kService)});
    auto *watcher = new QDBusPendingCallWatcher(
        m_connection.asyncCall(call, kStartupCallTimeoutMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher, cycle, allowActivation] {
                const QDBusPendingReply<QString> reply = *watcher;
                watcher->deleteLater();
                if (m_refresh != cycle || !runningGeneration(cycle->generation)
                    || cycle->failed) {
                    return;
                }
                if (reply.isError()) {
                    if (allowActivation
                        && reply.error().name()
                            == QStringLiteral("org.freedesktop.DBus.Error.NameHasNoOwner")) {
                        activateService(cycle);
                    } else {
                        failRefresh(cycle, QStringLiteral("upower-unavailable"));
                    }
                    return;
                }
                if (reply.value().isEmpty()) {
                    failRefresh(cycle, QStringLiteral("upower-unavailable"));
                    return;
                }
                cycle->owner = reply.value();
                readServiceProperties(cycle);
                enumerateDevices(cycle);
            });
}

void UpowerBatteryCollaborator::activateService(
    const std::shared_ptr<RefreshCycle> &cycle)
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("StartServiceByName"));
    call.setArguments({QString::fromLatin1(kService), quint32(0)});
    auto *watcher = new QDBusPendingCallWatcher(
        m_connection.asyncCall(call, kStartupCallTimeoutMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher, cycle] {
                const QDBusPendingReply<quint32> reply = *watcher;
                watcher->deleteLater();
                // AGENT-GUARD: Owner-change refreshes and stop/restart supersede
                // activation. Its late result cannot revoke newer battery truth.
                if (m_refresh != cycle || !runningGeneration(cycle->generation)
                    || cycle->failed) {
                    return;
                }
                if (reply.isError() || (reply.value() != 1 && reply.value() != 2)) {
                    failRefresh(cycle, QStringLiteral("upower-unavailable"));
                    return;
                }
                // AGENT-CONTRACT: Activation requests residency, never authority.
                // Resolve the unique owner before the existing atomic read cycle;
                // this read-only startup path must never replay a mutation.
                resolveOwner(cycle, false);
            });
}

bool UpowerBatteryCollaborator::acceptReplyOwner(
    const std::shared_ptr<RefreshCycle> &cycle, const QString &owner)
{
    if (m_refresh != cycle || !runningGeneration(cycle->generation)
        || cycle->failed || owner.isEmpty()) {
        return false;
    }
    if (cycle->owner.isEmpty()) {
        cycle->owner = owner;
    }
    if (cycle->owner != owner) {
        failRefresh(cycle, QStringLiteral("upower-unavailable"));
        return false;
    }
    adoptOwner(owner);
    return m_activeOwner == owner;
}

void UpowerBatteryCollaborator::adoptOwner(const QString &owner)
{
    if (owner.isEmpty()) {
        return;
    }
    const bool changed = !m_lastOwner.isEmpty() && m_lastOwner != owner;
    m_activeOwner = owner;
    m_lastOwner = owner;
    if (changed && !m_epochAdvancedForLoss) {
        Q_EMIT authorityReplaced(m_generation);
    }
    m_epochAdvancedForLoss = false;
}

void UpowerBatteryCollaborator::readServiceProperties(
    const std::shared_ptr<RefreshCycle> &cycle)
{
    getAllProperties(
        m_connection, QString::fromLatin1(kService), QString::fromLatin1(kRootPath),
        QString::fromLatin1(kRootInterface), this,
        [this, cycle](const QVariantMap &properties, const QString &owner) {
            if (!acceptReplyOwner(cycle, owner)) {
                return;
            }
            bool onBattery = false;
            if (!optionalBool(properties, QStringLiteral("OnBattery"), onBattery)) {
                failRefresh(cycle, QStringLiteral("upower-malformed"));
                return;
            }
            cycle->onBattery = onBattery;
            cycle->serviceReady = true;
            tryPublish(cycle);
        },
        [this, cycle](const QString &) {
            failRefresh(cycle, QStringLiteral("upower-unavailable"));
        });
}

void UpowerBatteryCollaborator::enumerateDevices(
    const std::shared_ptr<RefreshCycle> &cycle)
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        cycle->owner, QString::fromLatin1(kRootPath),
        QString::fromLatin1(kRootInterface), QStringLiteral("EnumerateDevices"));
    auto *watcher = new QDBusPendingCallWatcher(m_connection.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher, cycle]() {
                const QDBusMessage reply = watcher->reply();
                watcher->deleteLater();
                if (!acceptReplyOwner(cycle, cycle->owner)) {
                    return;
                }
                if (reply.type() != QDBusMessage::ReplyMessage
                    || reply.arguments().size() != 1) {
                    failRefresh(cycle, QStringLiteral("upower-unavailable"));
                    return;
                }
                QStringList paths;
                if (!readObjectPathArray(reply.arguments().constFirst(), paths)) {
                    failRefresh(cycle, QStringLiteral("upower-malformed"));
                    return;
                }
                cycle->enumerationReady = true;
                cycle->pendingDevices = paths.size();
                for (const QString &path : paths) {
                    readDeviceProperties(cycle, path);
                }
                tryPublish(cycle);
            });
}

void UpowerBatteryCollaborator::readDeviceProperties(
    const std::shared_ptr<RefreshCycle> &cycle, const QString &objectPath)
{
    getAllProperties(
        m_connection, QString::fromLatin1(kService), objectPath,
        QString::fromLatin1(kDeviceInterface), this,
        [this, cycle, objectPath](const QVariantMap &properties,
                                  const QString &owner) {
            if (!acceptReplyOwner(cycle, owner)) {
                return;
            }
            UpowerDeviceTruth truth;
            if (!decodeUpowerDevice(objectPath, properties, truth)) {
                failRefresh(cycle, QStringLiteral("upower-malformed"));
                return;
            }
            PeripheralBattery peripheral;
            const auto decoded = decodePeripheral(objectPath, properties, peripheral);
            if (decoded == PeripheralDecode::Accepted) cycle->peripherals.insert(objectPath, peripheral);
            else if (decoded == PeripheralDecode::Malformed) ++cycle->omittedPeripherals;
            cycle->devices.insert(objectPath, std::move(truth));
            --cycle->pendingDevices;
            tryPublish(cycle);
        },
        [this, cycle](const QString &) {
            failRefresh(cycle, QStringLiteral("upower-unavailable"));
        });
}

void UpowerBatteryCollaborator::failRefresh(
    const std::shared_ptr<RefreshCycle> &cycle, const QString &reasonCode)
{
    if (m_refresh != cycle || !runningGeneration(cycle->generation)
        || cycle->failed) {
        return;
    }
    cycle->failed = true;
    m_lastFacts.reset();
    m_lastPeripherals.reset();
    Q_EMIT statusUnavailable(cycle->generation, reasonCode);
}

void UpowerBatteryCollaborator::tryPublish(
    const std::shared_ptr<RefreshCycle> &cycle)
{
    if (m_refresh != cycle || !runningGeneration(cycle->generation)
        || cycle->failed || !cycle->serviceReady || !cycle->enumerationReady
        || cycle->pendingDevices != 0) {
        return;
    }
    BatteryFacts facts;
    facts.onBattery = cycle->onBattery;
    QStringList paths = cycle->devices.keys();
    std::sort(paths.begin(), paths.end());
    for (const QString &path : paths) {
        const UpowerDeviceTruth &truth = cycle->devices.value(path);
        facts.acPresent = facts.acPresent || truth.acPresent;
        if (truth.hasSupply) {
            facts.supplies.push_back(truth.supply);
        }
    }
    PeripheralFacts peripherals;
    peripherals.omittedCount = cycle->omittedPeripherals;
    QStringList peripheralPaths = cycle->peripherals.keys();
    std::sort(peripheralPaths.begin(), peripheralPaths.end());
    for (const QString &path : peripheralPaths) {
        if (peripherals.devices.size() == kMaxPeripheralBatteries) {
            ++peripherals.omittedCount; peripherals.truncated = true;
        } else peripherals.devices.push_back(cycle->peripherals.value(path));
    }
    QPointer<UpowerBatteryCollaborator> guard(this);
    if (m_lastFacts != facts) {
        m_lastFacts = facts;
        Q_EMIT factsChanged(cycle->generation, facts);
    }
    if (!guard || m_refresh != cycle || !runningGeneration(cycle->generation)) return;
    if (m_lastPeripherals != peripherals) {
        m_lastPeripherals = peripherals;
        Q_EMIT peripheralFactsChanged(cycle->generation, peripherals);
    }
}

void UpowerBatteryCollaborator::onAnyPropertiesChanged(
    const QDBusMessage &message)
{
    if (!m_running || message.arguments().isEmpty()) {
        return;
    }
    const QString interfaceName = message.arguments().constFirst().toString();
    if ((message.path() == QString::fromLatin1(kRootPath)
         && interfaceName == QString::fromLatin1(kRootInterface))
        || interfaceName == QString::fromLatin1(kDeviceInterface)) {
        requestRefresh();
    }
}

void UpowerBatteryCollaborator::onUpowerOwnerChanged(
    const QString &name, const QString &oldOwner, const QString &newOwner)
{
    Q_UNUSED(name)
    Q_UNUSED(oldOwner)
    Q_UNUSED(newOwner)
    if (!m_running) {
        return;
    }
    m_refresh.reset();
    m_lastFacts.reset();
    m_lastPeripherals.reset();
    const QDBusReply<QString> resolved =
        m_connection.interface()->serviceOwner(QString::fromLatin1(kService));
    const QString currentOwner = resolved.isValid() ? resolved.value() : QString();
    if (currentOwner.isEmpty()) {
        if (!m_activeOwner.isEmpty()) {
            m_epochAdvancedForLoss = true;
            Q_EMIT authorityReplaced(m_generation);
        }
        m_activeOwner.clear();
        Q_EMIT statusUnavailable(m_generation,
                                 QStringLiteral("upower-unavailable"));
        return;
    }
    const bool replacement = !m_activeOwner.isEmpty()
        && m_activeOwner != currentOwner;
    adoptOwner(currentOwner);
    if (replacement) {
        Q_EMIT statusUnavailable(m_generation,
                                 QStringLiteral("upower-unavailable"));
    }
    beginRefresh();
}

void UpowerBatteryCollaborator::onDeviceAdded(const QDBusObjectPath &device)
{
    if (m_running && !device.path().isEmpty()) {
        requestRefresh();
    }
}

void UpowerBatteryCollaborator::onDeviceRemoved(const QDBusObjectPath &device)
{
    if (m_running && !device.path().isEmpty()) {
        requestRefresh();
    }
}

} // namespace QindaQt::Power::Upstream

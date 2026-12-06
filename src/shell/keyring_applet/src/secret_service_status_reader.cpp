// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service_status_reader.h"

#include "secret_service_wire.h"

namespace QindaQt::Shell::KeyringApplet {

namespace Wire = SecretServiceWire;

namespace {
constexpr int kDebounceMs = 40;
} // namespace

SecretServiceStatusReader::SecretServiceStatusReader(const QDBusConnection &bus,
                                                     const int callTimeoutMs, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_timeoutMs(callTimeoutMs)
    , m_watcher(QString(Wire::ServiceName), bus, QDBusServiceWatcher::WatchForOwnerChange)
{
    Wire::registerWireTypes();
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(kDebounceMs);
    connect(&m_debounce, &QTimer::timeout, this, &SecretServiceStatusReader::beginRead);
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            &SecretServiceStatusReader::onOwnerChanged);
}

SecretServiceStatusReader::~SecretServiceStatusReader() = default;

void SecretServiceStatusReader::start()
{
    if (m_started) {
        return;
    }
    m_started = true;
    for (const QLatin1StringView signal : {QLatin1StringView("CollectionChanged"),
                                           QLatin1StringView("CollectionCreated"),
                                           QLatin1StringView("CollectionDeleted")}) {
        m_bus.connect(QString(Wire::ServiceName), QString(Wire::RootPath),
                      QString(Wire::ServiceInterface), QString(signal), this,
                      SLOT(onCollectionSignal(QDBusObjectPath)));
    }
    // An empty path matches every object; the slot filters to collection
    // paths so item-level property churn never restarts a read.
    m_bus.connect(QString(Wire::ServiceName), QString(), QString(Wire::PropertiesInterface),
                  QStringLiteral("PropertiesChanged"), this,
                  SLOT(onPropertiesChanged(QDBusMessage)));
    beginRead();
}

void SecretServiceStatusReader::refresh()
{
    if (m_started) {
        beginRead();
    }
}

void SecretServiceStatusReader::onOwnerChanged(const QString &, const QString &,
                                               const QString &newOwner)
{
    // AGENT-GUARD: drop the previous owner's answer at once. A vanished
    // service must not keep a stale "unlocked" padlock on screen while the
    // debounced re-read runs; and a new owner's state is unknown until read.
    ++m_generation;
    KeyringStatus next;
    next.serviceAvailable = !newOwner.isEmpty();
    publish(next);
    if (next.serviceAvailable) {
        m_debounce.start();
    }
}

void SecretServiceStatusReader::onCollectionSignal(const QDBusObjectPath &)
{
    m_debounce.start();
}

void SecretServiceStatusReader::onPropertiesChanged(const QDBusMessage &message)
{
    if (!message.path().startsWith(Wire::CollectionPathPrefix)) {
        return;
    }
    const QVariantList arguments = message.arguments();
    if (arguments.size() < 2 || arguments.at(0).toString() != Wire::CollectionInterface) {
        return;
    }
    // The changed-properties dictionary arrives as a QDBusArgument; any
    // Collection property change is cheap to answer with a fresh read, and
    // checking for "Locked" specifically would couple this to marshalling.
    m_debounce.start();
}

void SecretServiceStatusReader::beginRead()
{
    const quint64 generation = ++m_generation;
    QDBusMessage probe = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameHasOwner"));
    probe.setArguments({QString(Wire::ServiceName)});
    probe.setAutoStartService(false);
    Wire::callAsync(m_bus, probe, m_timeoutMs, this, [this, generation](const QDBusMessage &reply) {
        if (generation != m_generation) {
            return;
        }
        if (!Wire::isOk(reply)) {
            // The bus itself did not answer; the service state is not known.
            publish(KeyringStatus{});
            return;
        }
        if (!reply.arguments().value(0).toBool()) {
            publish(KeyringStatus{});
            return;
        }
        probeDefaultCollection(generation);
    });
}

void SecretServiceStatusReader::probeDefaultCollection(const quint64 generation)
{
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(QString(Wire::RootPath), QString(Wire::ServiceInterface),
                          QStringLiteral("ReadAlias"), {QStringLiteral("default")}),
        m_timeoutMs, this, [this, generation](const QDBusMessage &reply) {
            if (generation != m_generation) {
                return;
            }
            KeyringStatus next;
            next.serviceAvailable = true;
            if (!Wire::isOk(reply)) {
                publish(next); // present but unanswered: Unknown
                return;
            }
            const QString path = Wire::pathArgument(reply, 0).path();
            if (path.isEmpty() || path == Wire::NoObject) {
                next.known = true; // answered: there is no default collection
                publish(next);
                return;
            }
            readLocked(generation, path);
        });
}

void SecretServiceStatusReader::readLocked(const quint64 generation, const QString &path)
{
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(path, QString(Wire::PropertiesInterface), QStringLiteral("Get"),
                          {QString(Wire::CollectionInterface), QStringLiteral("Locked")}),
        m_timeoutMs, this, [this, generation](const QDBusMessage &reply) {
            if (generation != m_generation) {
                return;
            }
            KeyringStatus next;
            next.serviceAvailable = true;
            const QVariant value = Wire::isOk(reply) ? Wire::propertyValue(reply) : QVariant();
            if (value.typeId() == QMetaType::Bool) {
                next.known = true;
                next.hasDefault = true;
                next.locked = value.toBool();
            }
            publish(next);
        });
}

void SecretServiceStatusReader::publish(const KeyringStatus &next)
{
    if (next == m_status) {
        return;
    }
    m_status = next;
    Q_EMIT statusChanged();
}

} // namespace QindaQt::Shell::KeyringApplet

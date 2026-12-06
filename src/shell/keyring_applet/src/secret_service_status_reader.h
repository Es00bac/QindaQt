// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_applet_types.h>

#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusMessage>
#include <QtDBus/QDBusObjectPath>
#include <QtDBus/QDBusServiceWatcher>

namespace QindaQt::Shell::KeyringApplet {

// Reads and tracks the default collection's Locked state over the standard
// Secret Service (docs/wiki/shell/keyring-applet.md):
//
//   NameHasOwner(org.freedesktop.secrets)        -> serviceAvailable
//   Service.ReadAlias("default")                 -> hasDefault + path
//   Properties.Get(Collection, "Locked")         -> locked
//
// and re-reads on Service.CollectionChanged / CollectionCreated /
// CollectionDeleted, a Collection PropertiesChanged that mentions Locked, and
// owner changes of the service name.
//
// AGENT-CONTRACT: nothing here blocks, and nothing here can start the
// service. The probe is NameHasOwner and every later call carries
// setAutoStartService(false); an absent owner is the neutral Unavailable
// state, never a launch. Single-threaded: owned and used on one thread.
//
// AGENT-NOTE: reads are debounced and generation-stamped. Unlocking a large
// keyring emits one PropertiesChanged per item, so a read chain restarts at
// most once per burst; a reply from a superseded chain is dropped so an old
// answer can never overwrite a newer one.
class SecretServiceStatusReader final : public QObject
{
    Q_OBJECT
public:
    explicit SecretServiceStatusReader(const QDBusConnection &bus, int callTimeoutMs = 5000,
                                       QObject *parent = nullptr);
    ~SecretServiceStatusReader() override;

    // Subscribes to the signals and starts the first read. Call once.
    void start();
    void refresh();
    [[nodiscard]] KeyringStatus status() const noexcept { return m_status; }

Q_SIGNALS:
    void statusChanged();

private Q_SLOTS:
    void onOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);
    void onCollectionSignal(const QDBusObjectPath &collection);
    void onPropertiesChanged(const QDBusMessage &message);

private:
    void beginRead();
    void probeDefaultCollection(quint64 generation);
    void readLocked(quint64 generation, const QString &path);
    void publish(const KeyringStatus &next);

    QDBusConnection m_bus;
    int m_timeoutMs;
    QDBusServiceWatcher m_watcher;
    QTimer m_debounce;
    KeyringStatus m_status;
    quint64 m_generation = 0;
    bool m_started = false;
};

} // namespace QindaQt::Shell::KeyringApplet

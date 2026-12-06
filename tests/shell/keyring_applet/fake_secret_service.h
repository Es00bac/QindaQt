// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtCore/QUuid>
#include <QtDBus/QDBusArgument>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusConnectionInterface>
#include <QtDBus/QDBusMessage>
#include <QtDBus/QDBusMetaType>
#include <QtDBus/QDBusObjectPath>
#include <QtDBus/QDBusVariant>
#include <QtDBus/QDBusVirtualObject>

namespace QindaQt::Shell::KeyringApplet::TestSupport
{

// A private dbus-daemon with a service directory the test controls. The
// directory holds an activation file for org.freedesktop.secrets whose
// program only touches a marker file, so a test can prove whether anything
// tried to start the keyring service. No test here contacts the host session
// bus, and nothing here can reach the real keyring.
class PrivateBus final
{
public:
    bool start()
    {
        if (!m_dir.isValid()) {
            return false;
        }
        const QString root = m_dir.path();
        QDir().mkpath(root + QStringLiteral("/services"));
        marker = root + QStringLiteral("/activated");
        const QString script = root + QStringLiteral("/activate.sh");
        {
            QFile file(script);
            if (!file.open(QIODevice::WriteOnly)) {
                return false;
            }
            file.write("#!/bin/sh\ntouch \"$1\"\n");
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        }
        {
            QFile file(root + QStringLiteral("/services/org.freedesktop.secrets.service"));
            if (!file.open(QIODevice::WriteOnly)) {
                return false;
            }
            file.write(QStringLiteral("[D-BUS Service]\nName=org.freedesktop.secrets\nExec=%1 %2\n")
                           .arg(script, marker)
                           .toUtf8());
        }
        {
            QFile file(root + QStringLiteral("/bus.conf"));
            if (!file.open(QIODevice::WriteOnly)) {
                return false;
            }
            file.write(QStringLiteral(
                           "<!DOCTYPE busconfig PUBLIC \"-//freedesktop//DTD D-Bus Bus "
                           "Configuration 1.0//EN\" "
                           "\"http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd\">\n"
                           "<busconfig><type>session</type>"
                           "<listen>unix:tmpdir=/tmp</listen>"
                           "<servicedir>%1/services</servicedir>"
                           "<policy context=\"default\"><allow send_destination=\"*\" "
                           "eavesdrop=\"true\"/><allow eavesdrop=\"true\"/><allow own=\"*\"/>"
                           "</policy></busconfig>\n")
                           .arg(root)
                           .toUtf8());
        }
        process.setProgram(QStringLiteral(QINDAQT_DBUS_DAEMON_EXECUTABLE));
        process.setArguments({QStringLiteral("--config-file=%1/bus.conf").arg(root),
                              QStringLiteral("--nofork"), QStringLiteral("--nopidfile"),
                              QStringLiteral("--print-address=1")});
        process.start();
        if (!process.waitForStarted() || !process.waitForReadyRead(5000)) {
            return false;
        }
        address = QString::fromUtf8(process.readLine()).trimmed();
        return !address.isEmpty();
    }

    QDBusConnection connect(const QString &label)
    {
        const QString name = label + QLatin1Char('-') + QUuid::createUuid().toString(QUuid::Id128);
        names.append(name);
        return QDBusConnection::connectToBus(address, name);
    }

    ~PrivateBus()
    {
        for (const QString &name : std::as_const(names)) {
            QDBusConnection::disconnectFromBus(name);
        }
        process.terminate();
        if (!process.waitForFinished(1000)) {
            process.kill();
            process.waitForFinished();
        }
    }

    [[nodiscard]] bool activationMarkerExists() const { return QFile::exists(marker); }

    QTemporaryDir m_dir;
    QProcess process;
    QString address;
    QString marker;
    QStringList names;
};

// A Secret Service stand-in that serves exactly the calls the applet makes and
// records them, in order, with the unique bus name of the sender. Like the
// real daemon it is one virtual object serving the whole subtree.
class FakeSecretService final : public QDBusVirtualObject
{
public:
    static inline const QString Root = QStringLiteral("/org/freedesktop/secrets");
    static inline const QString Default = QStringLiteral("/org/freedesktop/secrets/collection/login");
    static inline const QString Other = QStringLiteral("/org/freedesktop/secrets/collection/other");
    static inline const QString Prompt = QStringLiteral("/org/freedesktop/secrets/prompt/u1");

    explicit FakeSecretService(const QDBusConnection &bus)
        : QDBusVirtualObject(), m_bus(bus)
    {
        qDBusRegisterMetaType<QList<QDBusObjectPath>>();
    }

    // A test that fails early must not leave the well-known name owned by a
    // connection that outlives it.
    ~FakeSecretService() override { withdraw(); }

    bool publish()
    {
        return m_bus.registerService(QStringLiteral("org.freedesktop.secrets"))
            && m_bus.registerVirtualObject(Root, this, QDBusConnection::SubPath);
    }
    void withdraw()
    {
        m_bus.unregisterObject(Root);
        m_bus.unregisterService(QStringLiteral("org.freedesktop.secrets"));
    }

    [[nodiscard]] QString introspect(const QString &) const override { return {}; }

    static QList<QDBusObjectPath> pathList(const QVariant &value)
    {
        return value.canConvert<QDBusArgument>()
            ? qdbus_cast<QList<QDBusObjectPath>>(value.value<QDBusArgument>())
            : value.value<QList<QDBusObjectPath>>();
    }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &c) override
    {
        if (m.type() != QDBusMessage::MethodCallMessage) {
            return false;
        }
        const QString sender = m.service();
        const QString iface = m.interface();
        const QString member = m.member();
        const QVariantList args = m.arguments();

        if (iface == QLatin1String("org.qindaqt.Keyring1") && member == QLatin1String("DeclareReason")) {
            log.append(QStringLiteral("DeclareReason|%1|%2").arg(sender, args.value(0).toString()));
            if (!declareReasonSupported) {
                c.send(m.createErrorReply(QDBusError::UnknownMethod, QStringLiteral("no")));
            } else {
                c.send(m.createReply(QVariant(true)));
            }
            return true;
        }
        if (iface == QLatin1String("org.freedesktop.Secret.Service")) {
            if (member == QLatin1String("ReadAlias")) {
                log.append(QStringLiteral("ReadAlias|%1|%2").arg(sender, args.value(0).toString()));
                c.send(m.createReply(QVariant::fromValue(
                    QDBusObjectPath(hasDefault ? Default : QStringLiteral("/")))));
                return true;
            }
            if (member == QLatin1String("Lock")) {
                const auto paths = pathList(args.value(0));
                QStringList joined;
                for (const auto &p : paths) {
                    joined.append(p.path());
                }
                log.append(QStringLiteral("Lock|%1|%2").arg(sender, joined.join(QLatin1Char(','))));
                setLocked(true);
                c.send(m.createReply({QVariant::fromValue(paths),
                                      QVariant::fromValue(QDBusObjectPath(QStringLiteral("/")))}));
                return true;
            }
            if (member == QLatin1String("Unlock")) {
                const auto paths = pathList(args.value(0));
                QStringList joined;
                for (const auto &p : paths) {
                    joined.append(p.path());
                }
                log.append(QStringLiteral("Unlock|%1|%2").arg(sender, joined.join(QLatin1Char(','))));
                if (unlockNeedsPrompt) {
                    c.send(m.createReply({QVariant::fromValue(QList<QDBusObjectPath>{}),
                                          QVariant::fromValue(QDBusObjectPath(Prompt))}));
                } else {
                    setLocked(false);
                    c.send(m.createReply({QVariant::fromValue(paths),
                                          QVariant::fromValue(QDBusObjectPath(QStringLiteral("/")))}));
                }
                return true;
            }
        }
        if (iface == QLatin1String("org.freedesktop.DBus.Properties") && member == QLatin1String("Get")) {
            const QString property = args.value(1).toString();
            if (m.path() == Root && property == QLatin1String("Collections")) {
                c.send(m.createReply(QVariant::fromValue(QDBusVariant(QVariant::fromValue(
                    QList<QDBusObjectPath>{QDBusObjectPath(Default), QDBusObjectPath(Other)})))));
                return true;
            }
            if (m.path() == Default && property == QLatin1String("Locked")) {
                log.append(QStringLiteral("GetLocked|%1").arg(sender));
                c.send(m.createReply(QVariant::fromValue(QDBusVariant(locked))));
                return true;
            }
        }
        if (iface == QLatin1String("org.freedesktop.Secret.Prompt") && m.path() == Prompt) {
            if (member == QLatin1String("Prompt")) {
                log.append(QStringLiteral("Prompt|%1|%2").arg(sender, args.value(0).toString()));
                c.send(m.createReply());
                if (!promptNeverCompletes) {
                    QTimer::singleShot(promptDelayMs, [this] { completePrompt(); });
                }
                return true;
            }
            if (member == QLatin1String("Dismiss")) {
                log.append(QStringLiteral("Dismiss|%1").arg(sender));
                c.send(m.createReply());
                return true;
            }
        }
        c.send(m.createErrorReply(QDBusError::UnknownMethod, QStringLiteral("unhandled")));
        return true;
    }

    // Flips the state the way the daemon does: standard PropertiesChanged on
    // the collection path.
    void setLocked(const bool value)
    {
        if (locked == value) {
            return;
        }
        locked = value;
        QDBusMessage changed = QDBusMessage::createSignal(
            Default, QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"));
        changed.setArguments({QStringLiteral("org.freedesktop.Secret.Collection"),
                              QVariantMap{{QStringLiteral("Locked"), value}}, QStringList{}});
        m_bus.send(changed);
    }
    // Item-level churn, as an unlock of a big keyring produces; the applet
    // must not treat it as a reason to re-read.
    void emitItemPropertiesChanged()
    {
        QDBusMessage changed = QDBusMessage::createSignal(
            Default + QStringLiteral("/1"), QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"));
        changed.setArguments({QStringLiteral("org.freedesktop.Secret.Item"),
                              QVariantMap{{QStringLiteral("Locked"), locked}}, QStringList{}});
        m_bus.send(changed);
    }
    void emitServiceSignal(const QString &name)
    {
        QDBusMessage signal = QDBusMessage::createSignal(
            Root, QStringLiteral("org.freedesktop.Secret.Service"), name);
        signal.setArguments({QVariant::fromValue(QDBusObjectPath(Default))});
        m_bus.send(signal);
    }
    [[nodiscard]] int count(const QString &prefix) const
    {
        int n = 0;
        for (const QString &line : log) {
            n += line.startsWith(prefix) ? 1 : 0;
        }
        return n;
    }
    [[nodiscard]] QString sender(const QString &prefix) const
    {
        for (const QString &line : log) {
            if (line.startsWith(prefix)) {
                return line.section(QLatin1Char('|'), 1, 1);
            }
        }
        return {};
    }

    bool hasDefault = true;
    bool locked = true;
    bool declareReasonSupported = true;
    bool unlockNeedsPrompt = false;
    bool promptDismisses = false;
    bool promptNeverCompletes = false;
    int promptDelayMs = 30;
    QStringList log;

private:
    void completePrompt()
    {
        if (!promptDismisses) {
            setLocked(false);
        }
        QDBusMessage done = QDBusMessage::createSignal(
            Prompt, QStringLiteral("org.freedesktop.Secret.Prompt"), QStringLiteral("Completed"));
        done.setArguments({promptDismisses, QVariant::fromValue(QDBusVariant(QString()))});
        m_bus.send(done);
    }

    QDBusConnection m_bus;
};

} // namespace QindaQt::Shell::KeyringApplet::TestSupport

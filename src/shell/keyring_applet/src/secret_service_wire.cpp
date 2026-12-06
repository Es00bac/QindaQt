// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service_wire.h"

#include <QtDBus/QDBusMetaType>
#include <QtDBus/QDBusVariant>

namespace QindaQt::Shell::KeyringApplet::SecretServiceWire {

void registerWireTypes()
{
    qDBusRegisterMetaType<QList<QDBusObjectPath>>();
}

QDBusMessage serviceCall(const QString &path, const QString &interface, const QString &member,
                         const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(ServiceName, path, interface, member);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return message;
}

QVariant propertyValue(const QDBusMessage &reply)
{
    const QVariantList arguments = reply.arguments();
    if (arguments.isEmpty()) {
        return {};
    }
    return qvariant_cast<QDBusVariant>(arguments.constFirst()).variant();
}

} // namespace QindaQt::Shell::KeyringApplet::SecretServiceWire

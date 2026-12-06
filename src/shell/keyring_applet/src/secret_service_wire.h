// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtCore/QLatin1StringView>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariant>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusMessage>
#include <QtDBus/QDBusObjectPath>
#include <QtDBus/QDBusPendingCallWatcher>

#include <utility>

// Wire names and the one asynchronous-call helper shared by the Secret
// Service status reader and operations (docs/wiki/shell/keyring-applet.md).
// Private to the D-Bus adapter library: the applet controller and QML never
// include this (tests/shell/keyring_applet/check_boundary.cmake).
namespace QindaQt::Shell::KeyringApplet::SecretServiceWire {

inline constexpr QLatin1StringView ServiceName{"org.freedesktop.secrets"};
inline constexpr QLatin1StringView RootPath{"/org/freedesktop/secrets"};
inline constexpr QLatin1StringView ServiceInterface{"org.freedesktop.Secret.Service"};
inline constexpr QLatin1StringView CollectionInterface{"org.freedesktop.Secret.Collection"};
inline constexpr QLatin1StringView PromptInterface{"org.freedesktop.Secret.Prompt"};
inline constexpr QLatin1StringView PropertiesInterface{"org.freedesktop.DBus.Properties"};
// ADR-0467 "Declared reasons": the daemon's native extension, on the same
// root object as the standard Service interface.
inline constexpr QLatin1StringView NativeInterface{"org.qindaqt.Keyring1"};
inline constexpr QLatin1StringView CollectionPathPrefix{"/org/freedesktop/secrets/collection/"};
// The Secret Service value for "no object" (no prompt needed / no alias).
inline constexpr QLatin1StringView NoObject{"/"};

// Registers the `ao` list type once so it can be sent and received.
void registerWireTypes();

// A method call that never starts the service.
// AGENT-GUARD: setAutoStartService(false) is what keeps a status read from
// launching a keyring daemon that the owner (or session) has stopped. The
// NameHasOwner probe runs first, but the owner can vanish between probe and
// call; without this flag that race would silently relaunch the service.
[[nodiscard]] QDBusMessage serviceCall(const QString &path, const QString &interface,
                                       const QString &member, const QVariantList &arguments = {});

// Sends `message` asynchronously with a timeout and invokes
// `handler(const QDBusMessage &reply)` on `context`'s thread. A timeout, a
// bus failure and a remote error all arrive as an error-type reply; the
// handler is not called if `context` is destroyed first.
template<typename Handler>
void callAsync(const QDBusConnection &bus, const QDBusMessage &message, const int timeoutMs,
               QObject *context, Handler handler)
{
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message, timeoutMs), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context,
                     [handler = std::move(handler)](QDBusPendingCallWatcher *done) mutable {
                         const QDBusMessage reply = done->reply();
                         done->deleteLater();
                         handler(reply);
                     });
}

[[nodiscard]] inline QDBusObjectPath pathArgument(const QDBusMessage &reply, const int index)
{
    const QVariantList arguments = reply.arguments();
    return index < arguments.size() ? qvariant_cast<QDBusObjectPath>(arguments.at(index))
                                    : QDBusObjectPath();
}

// Unwraps the variant of an org.freedesktop.DBus.Properties.Get reply.
[[nodiscard]] QVariant propertyValue(const QDBusMessage &reply);

[[nodiscard]] inline bool isOk(const QDBusMessage &reply)
{
    return reply.type() == QDBusMessage::ReplyMessage;
}

} // namespace QindaQt::Shell::KeyringApplet::SecretServiceWire

// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_bus.h"
#include <QDBusArgument>
#include <QDBusError>
#include <QDBusObjectPath>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QEventLoop>
#include <QTimer>
#include <sys/stat.h>
#include <unistd.h>

namespace qindaqt::keyring::ctl {
namespace {
constexpr auto SecretsName = "org.freedesktop.secrets";
constexpr auto NativeName = "org.qindaqt.Keyring1";
constexpr auto SecretsRoot = "/org/freedesktop/secrets";
constexpr auto ServiceInterface = "org.freedesktop.Secret.Service";
constexpr auto CollectionInterface = "org.freedesktop.Secret.Collection";
constexpr auto PromptInterface = "org.freedesktop.Secret.Prompt";
constexpr auto NativeInterface = "org.qindaqt.Keyring1";
constexpr int CallTimeoutMs = 8000;
const QString NoObject = QStringLiteral("/");

bool isOwnSocket(const QString &path) {
    struct stat info{};
    return ::stat(path.toLocal8Bit().constData(), &info) == 0 && S_ISSOCK(info.st_mode) && info.st_uid == geteuid();
}
// The user's session bus without assuming a desktop. A process started by sshd
// usually has no DBUS_SESSION_BUS_ADDRESS, no DISPLAY and no WAYLAND_DISPLAY,
// and libdbus would then try to autolaunch a bus through X11.
// AGENT-GUARD: without DBUS_SESSION_BUS_ADDRESS use exactly one well-known
// socket, $XDG_RUNTIME_DIR/bus when XDG_RUNTIME_DIR is an absolute path, else
// /run/user/UID/bus, and only if it is a socket owned by the caller. When it is
// missing the result is a disconnected connection (callers report "service
// unavailable"); never fall back to QDBusConnection::sessionBus() here, which
// would autolaunch. A set XDG_RUNTIME_DIR is trusted exclusively, so a test or
// sandbox pointing it at an empty directory can never reach the live bus.
QDBusConnection connectSessionBus() {
    if (!qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS")) return QDBusConnection::sessionBus();
    const auto runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    const auto socket = runtime.startsWith('/') ? runtime + QStringLiteral("/bus")
                                                : QStringLiteral("/run/user/%1/bus").arg(geteuid());
    if (isOwnSocket(socket))
        return QDBusConnection::connectToBus(QStringLiteral("unix:path=%1").arg(socket), QStringLiteral("qindaqt-keyringctl"));
    return QDBusConnection(QStringLiteral("qindaqt-keyringctl-no-bus"));
}

// Receives the daemon's targeted Prompt.Completed signal.
class PromptWaiter final : public QObject {
    Q_OBJECT
public:
    explicit PromptWaiter(QEventLoop &loop) : loop_(loop) {}
    bool completed() const { return completed_; }
    bool dismissed() const { return dismissed_; }
public Q_SLOTS:
    void finished(bool dismissed, const QDBusVariant &) { completed_ = true; dismissed_ = dismissed; loop_.quit(); }
private:
    QEventLoop &loop_;
    bool completed_ = false, dismissed_ = true;
};
}
KeyringBus::KeyringBus(bool activate) : bus_(connectSessionBus()), activate_(activate) {}
Result KeyringBus::classify(const QDBusMessage &reply) {
    if (reply.type() != QDBusMessage::ErrorMessage) return Result::Ok;
    // Without activation the bus answers a call to an unowned name this way, and
    // QtDBus has no enumerator for it.
    if (QDBusError(reply).name() == QLatin1String("org.freedesktop.DBus.Error.NameHasNoOwner")) return Result::Unavailable;
    switch (QDBusError(reply).type()) {
    case QDBusError::ServiceUnknown: case QDBusError::NoReply: case QDBusError::Disconnected:
    case QDBusError::NoServer: case QDBusError::Timeout: case QDBusError::TimedOut:
    case QDBusError::NoNetwork: return Result::Unavailable;
    default: return Result::Refused;
    }
}
QDBusMessage KeyringBus::call(const QString &service, const QString &path, const QString &interface,
                              const QString &member, const QVariantList &arguments) {
    auto message = QDBusMessage::createMethodCall(service, path, interface, member);
    message.setArguments(arguments);
    message.setAutoStartService(activate_);
    return bus_.call(message, QDBus::Block, CallTimeoutMs);
}
bool KeyringBus::declareReason(const QString &reason, QString &problem) {
    if (!bus_.isConnected()) { problem = QStringLiteral("the session bus is not available"); return false; }
    const auto reply = call(NativeName, SecretsRoot, NativeInterface, QStringLiteral("DeclareReason"), {reason});
    if (reply.type() == QDBusMessage::ErrorMessage) {
        problem = QStringLiteral("the keyring service did not answer (%1)").arg(QDBusError(reply).name());
        return false;
    }
    if (reply.arguments().value(0).toBool()) return true;
    problem = QStringLiteral("the keyring service rejected the reason (it must be 1 to 600 characters)");
    return false;
}
DefaultCollection KeyringBus::defaultCollection() {
    DefaultCollection found;
    if (!bus_.isConnected()) return found;
    const auto alias = call(SecretsName, SecretsRoot, ServiceInterface, QStringLiteral("ReadAlias"), {QStringLiteral("default")});
    found.result = classify(alias);
    if (found.result != Result::Ok) return found;
    const auto path = alias.arguments().value(0).value<QDBusObjectPath>().path();
    if (path.isEmpty() || path == NoObject) return found;
    const auto locked = call(SecretsName, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"),
                             {QString(CollectionInterface), QStringLiteral("Locked")});
    found.result = classify(locked);
    if (found.result != Result::Ok) return found;
    found.path = path;
    found.locked = locked.arguments().value(0).value<QDBusVariant>().variant().toBool();
    return found;
}
Result KeyringBus::unlock(const QString &collectionPath, int promptTimeoutMs) {
    const auto reply = call(SecretsName, SecretsRoot, ServiceInterface, QStringLiteral("Unlock"),
                            {QVariant::fromValue(QList<QDBusObjectPath>{QDBusObjectPath(collectionPath)})});
    if (const auto result = classify(reply); result != Result::Ok) return result;
    const auto prompt = reply.arguments().value(1).value<QDBusObjectPath>().path();
    if (!prompt.isEmpty() && prompt != NoObject) {
        QEventLoop loop;
        PromptWaiter waiter(loop);
        // Subscribe before starting the prompt so a fast Completed is not missed.
        if (!bus_.connect(SecretsName, prompt, PromptInterface, QStringLiteral("Completed"),
                          &waiter, SLOT(finished(bool,QDBusVariant)))) return Result::Unavailable;
        QDBusServiceWatcher gone(SecretsName, bus_, QDBusServiceWatcher::WatchForUnregistration);
        QObject::connect(&gone, &QDBusServiceWatcher::serviceUnregistered, &loop, &QEventLoop::quit);
        QTimer::singleShot(promptTimeoutMs, &loop, &QEventLoop::quit);
        const auto started = call(SecretsName, prompt, PromptInterface, QStringLiteral("Prompt"), {QString()});
        if (const auto result = classify(started); result != Result::Ok) return result;
        loop.exec();
        bus_.disconnect(SecretsName, prompt, PromptInterface, QStringLiteral("Completed"),
                        &waiter, SLOT(finished(bool,QDBusVariant)));
        if (!waiter.completed()) {
            call(SecretsName, prompt, PromptInterface, QStringLiteral("Dismiss"));
            return Result::Refused;
        }
        if (waiter.dismissed()) return Result::Refused;
    }
    // The signal is not authority: the collection's own state decides success.
    const auto state = defaultCollection();
    if (state.result != Result::Ok) return state.result;
    return !state.path.isEmpty() && !state.locked ? Result::Ok : Result::Refused;
}
Result KeyringBus::lockAll() {
    const auto listed = call(SecretsName, SecretsRoot, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"),
                             {QString(ServiceInterface), QStringLiteral("Collections")});
    if (const auto result = classify(listed); result != Result::Ok) return result;
    const auto collections = qdbus_cast<QList<QDBusObjectPath>>(
        listed.arguments().value(0).value<QDBusVariant>().variant().value<QDBusArgument>());
    if (collections.isEmpty()) return Result::Ok;
    const auto reply = call(SecretsName, SecretsRoot, ServiceInterface, QStringLiteral("Lock"), {QVariant::fromValue(collections)});
    if (const auto result = classify(reply); result != Result::Ok) return result;
    const auto locked = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().value(0).value<QDBusArgument>());
    const auto prompt = reply.arguments().value(1).value<QDBusObjectPath>().path();
    return locked.size() == collections.size() && (prompt.isEmpty() || prompt == NoObject) ? Result::Ok : Result::Refused;
}
}
#include "keyring_bus.moc"

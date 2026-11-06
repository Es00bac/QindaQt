// SPDX-License-Identifier: LGPL-3.0-or-later
// Private-bus fixture for the native GlobalShortcuts backend: the real
// adaptor, request registry and session lifetimes, with injected fakes for
// the compositor's Shortcuts1 authority, the frontend PermissionStore and the
// editor. Runs only under dbus-run-session with private-bus.conf (no service
// directories), so nothing here can reach the user's real portal or store.
#pragma once
#include "global_shortcuts_adaptor.h"
#include "shortcut_approval.h"
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QEventLoop>
#include <QJsonArray>
#include <QTimer>
#include <memory>
#include <qindaqt/services/shortcuts_client/transport.h>
namespace ShortcutFixture {
using namespace QindaQt::Services::Portal;
using AppPermissions = QMap<QString, QStringList>;
inline constexpr auto Backend = "org.freedesktop.impl.portal.desktop.qindaqt";
inline constexpr auto Root = "/org/freedesktop/portal/desktop";
inline constexpr auto Iface = "org.freedesktop.impl.portal.GlobalShortcuts";
inline constexpr auto Token = "gabbee_session_shortcuts";
// Compositor authority stand-in. Exported on the backend's own connection so
// the transport's blocking calls are delivered locally, as in the bridge test.
class FakeAuthority final : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.qindaqt.Shortcuts1")
public:
  QMap<QString, QStringList> keys; // component + '\x1f' + action -> keys
  QString componentOf(const QString &action) const {
    for (auto it = keys.cbegin(); it != keys.cend(); ++it)
      if (it.key().section(QChar(0x1f), 1) == action) return it.key().section(QChar(0x1f), 0, 0);
    return {};
  }
public Q_SLOTS:
  Q_SCRIPTABLE bool Register(const QString &component, const QString &action, const QString &,
                             const QStringList &wanted, bool, bool, QString &conflict) {
    const auto id = component + QChar(0x1f) + action;
    for (auto it = keys.cbegin(); it != keys.cend(); ++it)
      for (const auto &key : wanted)
        if (it.key() != id && it->contains(key)) { conflict = it.key(); return false; }
    keys.insert(id, wanted);
    return true;
  }
  Q_SCRIPTABLE bool Unregister(const QString &component, const QString &action) {
    return keys.remove(component + QChar(0x1f) + action) > 0;
  }
  Q_SCRIPTABLE QStringList Conflicts(const QStringList &, const QString &, const QString &) { return {}; }
};
// Frontend PermissionStore stand-in on its own connection, like the real one.
class FakeStore final : public QDBusVirtualObject {
  Q_OBJECT
public:
  struct Row { AppPermissions permissions; QVariant data; };
  QMap<QString, Row> rows; // table + '/' + id
  QString introspect(const QString &) const override { return {}; }
  bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override {
    const auto args = message.arguments();
    const auto key = [&args] { return args.at(0).toString() + QLatin1Char('/') + args.at(1).toString(); };
    if (message.member() == QLatin1String("Lookup") && rows.contains(key())) {
      const auto &row = rows[key()];
      connection.send(message.createReply({QVariant::fromValue(row.permissions),
                                           QVariant::fromValue(QDBusVariant(row.data))}));
    } else if (message.member() == QLatin1String("Lookup")) {
      connection.send(message.createErrorReply(QStringLiteral("org.freedesktop.portal.Error.NotFound"), {}));
    } else if (message.member() == QLatin1String("Set") && message.signature() == QLatin1String("sbsa{sas}v")) {
      rows[args.at(0).toString() + QLatin1Char('/') + args.at(2).toString()] = {
          qdbus_cast<AppPermissions>(args.at(3)), args.at(4).value<QDBusVariant>().variant()};
      connection.send(message.createReply());
    } else if (message.member() == QLatin1String("List")) {
      QStringList ids;
      const QString prefix = args.at(0).toString() + QLatin1Char('/');
      for (auto it = rows.cbegin(); it != rows.cend(); ++it)
        if (it.key().startsWith(prefix)) ids.append(it.key().mid(prefix.size()));
      if (ids.isEmpty()) connection.send(message.createErrorReply(QStringLiteral("org.freedesktop.portal.Error.NotFound"), {}));
      else connection.send(message.createReply({QVariant::fromValue(ids)}));
    } else {
      return false;
    }
    return true;
  }
};
// Editor stand-in. Answers with the offered rows, optionally overriding keys.
class FakeUi final : public ShortcutUi {
  Q_OBJECT
public:
  bool unlocked = true, live = true, answer = true;
  QHash<QString, QString> choose; // id -> portable key the user types instead
  int asked = 0;
  QJsonObject last;
  bool admitted() const override { return live && unlocked; }
  bool sessionLive() const override { return live; }
  void ask(RequestToken token, const QJsonObject &frame) override {
    ++asked;
    last = frame;
    if (!answer) return;
    QTimer::singleShot(0, this, [this, token, frame] {
      auto rows = frame.value("shortcuts").toArray();
      for (qsizetype i = 0; i < rows.size(); ++i) {
        auto row = rows[i].toObject();
        if (choose.contains(row.value("id").toString())) row["key"] = choose.value(row.value("id").toString());
        rows[i] = row;
      }
      Q_EMIT completed(token, RequestResponse::Success, {{"shortcuts", rows}});
    });
  }
  void cancel(RequestToken) override {}
};
inline QString escaped(const QDBusConnection &connection) {
  return connection.baseService().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
}
inline QDBusMessage wait(QDBusPendingCall call) {
  QDBusPendingCallWatcher pending(call);
  QEventLoop loop;
  QObject::connect(&pending, &QDBusPendingCallWatcher::finished, &loop, &QEventLoop::quit);
  if (!pending.isFinished()) loop.exec();
  return pending.reply();
}
// One portal frontend plus the backend under test, all on one private bus.
struct Portal {
  QDBusConnection bus = QDBusConnection::sessionBus();
  QDBusConnection frontend = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "frontend");
  QDBusConnection storeBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "store");
  FakeAuthority authority;
  FakeStore store;
  FakeUi ui;
  QObject host;
  std::unique_ptr<QindaQt::Services::Shortcuts::QtShortcutTransport> native;
  std::unique_ptr<RequestRegistry> requests;
  std::unique_ptr<GlobalShortcutsAdaptor> adaptor;
  bool start() {
    qDBusRegisterMetaType<AppPermissions>();
    if (!bus.registerObject("/org/qindaqt/Shortcuts1", &authority, QDBusConnection::ExportScriptableSlots) ||
        !bus.registerService("org.qindaqt.Shortcuts1") ||
        !storeBus.registerVirtualObject("/org/freedesktop/impl/portal/PermissionStore", &store) ||
        !storeBus.registerService("org.freedesktop.impl.portal.PermissionStore") ||
        !frontend.registerService("org.freedesktop.portal.Desktop"))
      return false;
    native = std::make_unique<QindaQt::Services::Shortcuts::QtShortcutTransport>(bus);
    requests = std::make_unique<RequestRegistry>(bus);
    adaptor = std::make_unique<GlobalShortcutsAdaptor>(host, *requests, ui, *native, bus);
    return native->available() && bus.registerService(Backend) &&
           bus.registerObject(Root, &host, QDBusConnection::ExportAdaptors);
  }
  ~Portal() {
    adaptor.reset();
    requests.reset();
    native.reset();
    bus.unregisterObject(Root);
    bus.unregisterService(Backend);
    bus.unregisterObject("/org/qindaqt/Shortcuts1");
    bus.unregisterService("org.qindaqt.Shortcuts1");
    QDBusConnection::disconnectFromBus("frontend");
    QDBusConnection::disconnectFromBus("store");
  }
  // A fresh application connection: a new unique name, i.e. a new run.
  // Names are process-unique so no test reuses another test's connection.
  static QDBusConnection app() {
    static int runs = 0;
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("app%1").arg(++runs));
  }
  // The app exits: drop this handle too, or Qt keeps the connection open.
  static void quit(QDBusConnection &app) {
    const auto name = app.name();
    app = QDBusConnection(QStringLiteral("closed"));
    QDBusConnection::disconnectFromBus(name);
  }
  static QString session(const QDBusConnection &app, const QString &token = Token) {
    return QStringLiteral("%1/session/%2/%3").arg(Root, escaped(app), token);
  }
  static QString request(const QDBusConnection &app, const QString &name) {
    return QStringLiteral("%1/request/%2/%3").arg(Root, escaped(app), name);
  }
  QDBusPendingCall send(const QString &member, const QVariantList &args) {
    auto call = QDBusMessage::createMethodCall(Backend, Root, Iface, member);
    call.setArguments(args);
    return frontend.asyncCall(call, 5000);
  }
  quint32 create(const QDBusConnection &app, const QString &token = Token, const QString &appId = {}) {
    const auto reply = wait(send("CreateSession",
        {QVariant::fromValue(QDBusObjectPath(request(app, "create_" + token))),
         QVariant::fromValue(QDBusObjectPath(session(app, token))), appId,
         QVariantMap{{"handle_token", "create_" + token}, {"session_handle_token", token}}}));
    return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().first().toUInt() : 99;
  }
  QDBusPendingCall bindAsync(const QDBusConnection &app, const PortalShortcuts &offered,
                             const QString &name, const QString &token = Token) {
    return send("BindShortcuts", {QVariant::fromValue(QDBusObjectPath(request(app, name))),
                                  QVariant::fromValue(QDBusObjectPath(session(app, token))),
                                  QVariant::fromValue(offered), QString(), QVariantMap{}});
  }
  quint32 bind(const QDBusConnection &app, const PortalShortcuts &offered, const QString &name,
               const QString &token = Token) {
    const auto reply = wait(bindAsync(app, offered, name, token));
    return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().first().toUInt() : 99;
  }
  QString rowKey(const QString &appId = {}, const QString &token = Token) const {
    return QString::fromLatin1(kShortcutApprovalTable) + QLatin1Char('/') +
           shortcutApprovalId(shortcutApprovalIdentity(appId, QStringLiteral("/s/") + token));
  }
};
inline PortalShortcuts gabbee(const QString &dictation = "XF86AudioNext") {
  return {{"dictation_push_to_talk", {{"description", "Gabbee dictation push to talk"}, {"preferred_trigger", dictation}}},
          {"command_push_to_talk", {{"description", "Gabbee command push to talk"}, {"preferred_trigger", "XF86AudioStop"}}}};
}
} // namespace ShortcutFixture

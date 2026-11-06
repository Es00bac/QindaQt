// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shortcut_approval_store.h"
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QMap>
namespace QindaQt::Services::Portal {
namespace {
using AppPermissions = QMap<QString, QStringList>;
constexpr auto service = "org.freedesktop.impl.portal.PermissionStore";
constexpr auto path = "/org/freedesktop/impl/portal/PermissionStore";
constexpr auto notFound = "org.freedesktop.portal.Error.NotFound";
QString table() { return QString::fromLatin1(kShortcutApprovalTable); }
// AGENT-GUARD: a row counts only when its sole grant is this exact app. The
// frontend's own session-persistence rows use the same shape, and Settings
// deletes only singleton grants, so a shared row is never ours to reuse.
bool grantsOnly(const AppPermissions &permissions, const QString &app) {
  return permissions.size() == 1 && permissions.firstKey() == app &&
         permissions.first() == QStringList{QStringLiteral("yes")};
}
} // namespace
ShortcutApprovalStore::ShortcutApprovalStore(QDBusConnection bus, QObject *parent)
    : QObject(parent), m_bus(std::move(bus)) {
  qDBusRegisterMetaType<AppPermissions>();
}
void ShortcutApprovalStore::call(const QString &method, const QVariantList &arguments,
                                 std::function<void(const QDBusMessage &)> reply) {
  auto message = QDBusMessage::createMethodCall(QLatin1String(service), QLatin1String(path),
                                                QLatin1String(service), method);
  message.setArguments(arguments);
  auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
  connect(watcher, &QDBusPendingCallWatcher::finished, this,
          [reply = std::move(reply)](QDBusPendingCallWatcher *done) {
            const QDBusMessage answer = done->reply();
            done->deleteLater();
            reply(answer);
          });
}
void ShortcutApprovalStore::lookup(const QString &app, const QString &identity,
                                   std::function<void(Found)> done) {
  call(QStringLiteral("Lookup"), {table(), shortcutApprovalId(identity)},
       [app, identity, done = std::move(done)](const QDBusMessage &reply) {
         Found found;
         if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() != 2 ||
             reply.signature() != QLatin1String("a{sas}v")) {
           done(found);
           return;
         }
         found.rowExists = true;
         const auto permissions = qdbus_cast<AppPermissions>(reply.arguments().first());
         const auto data = reply.arguments().at(1).value<QDBusVariant>().variant();
         if (!grantsOnly(permissions, app) || data.metaType() != QMetaType::fromType<QString>()) {
           done(found);
           return;
         }
         auto approval = decodeShortcutApproval(data.toString());
         if (approval && approval->identity == identity)
           found.approval = std::move(approval);
         done(found);
       });
}
void ShortcutApprovalStore::remember(const QString &app, const ShortcutApproval &approval,
                                     bool rowExists) {
  if (rowExists) {
    set(app, approval);
    return;
  }
  call(QStringLiteral("List"), {table()}, [this, app, approval](const QDBusMessage &reply) {
    const bool empty = reply.type() == QDBusMessage::ErrorMessage &&
                       reply.errorName() == QLatin1String(notFound);
    const bool listed = reply.type() == QDBusMessage::ReplyMessage &&
                        reply.signature() == QLatin1String("as");
    if (empty ||
        (listed && qdbus_cast<QStringList>(reply.arguments().first()).size() <
                       kShortcutApprovalLimit))
      set(app, approval);
  });
}
void ShortcutApprovalStore::set(const QString &app, const ShortcutApproval &approval) {
  call(QStringLiteral("Set"),
       {table(), true, shortcutApprovalId(approval.identity),
        QVariant::fromValue(AppPermissions{{app, {QStringLiteral("yes")}}}),
        QVariant::fromValue(QDBusVariant(encodeShortcutApproval(approval)))},
       [](const QDBusMessage &) {});
}
} // namespace QindaQt::Services::Portal

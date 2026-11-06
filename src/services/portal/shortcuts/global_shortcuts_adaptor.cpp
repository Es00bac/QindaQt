// SPDX-License-Identifier: LGPL-3.0-or-later
#include "global_shortcuts_adaptor.h"
#include "shortcut_approval_store.h"
#include "shortcut_sessions_p.h"
#include <QCryptographicHash>
#include <QDBusVariant>
#include <QSet>
#include <algorithm>
namespace QindaQt::Services::Portal {
namespace {
QString componentFor(const QString &path) {
  return QStringLiteral("qindaqt.portal.") +
         QString::fromLatin1(
             QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256)
                 .toHex());
}
QString optionString(const QVariant &wire) {
  const QVariant value = wire.metaType() == QMetaType::fromType<QDBusVariant>()
                             ? wire.value<QDBusVariant>().variant() : wire;
  return value.metaType() == QMetaType::fromType<QString>() ? value.toString() : QString{};
}
bool requestOptions(const QVariantMap &options, const QString &request,
                    const QString &session = {}) {
  // AGENT-CONTRACT: xdg-desktop-portal forwards the optional handle_token
  // and required CreateSession session_handle_token. Validate supplied tokens
  // against frontend-created paths; clients may omit handle_token entirely.
  if (options.size() != (session.isEmpty() ? 0 : 1) +
                            int(options.contains("handle_token")))
    return false;
  if (options.contains("handle_token") &&
      optionString(options.value("handle_token")) != request.section('/', -1))
    return false;
  return session.isEmpty() ||
         optionString(options.value("session_handle_token")) ==
             session.section('/', -1);
}
QVariantMap publication(const ShortcutDrafts &drafts) {
  return {{"shortcuts", QVariant::fromValue(shortcutDescriptions(drafts))}};
}
} // namespace
class GlobalShortcutsAdaptor::Private {
public:
  struct Pending {
    QString path, app, parent, identity;
    ShortcutDrafts requested; // exactly as the app offered them
    ShortcutDrafts offered;   // what the editor starts from
    bool rowExists = false;
    bool asked = false; // the editor is open; before that the store is read
  };
  GlobalShortcutsAdaptor &adaptor;
  RequestRegistry &requests;
  ShortcutUi &ui;
  QindaQt::Services::Shortcuts::QtShortcutTransport &native;
  ShortcutSessions sessions;
  ShortcutApprovalStore approvals;
  QHash<QString, ShortcutDrafts> bindings;
  QHash<RequestToken, Pending> pending;
  Private(GlobalShortcutsAdaptor &owner, RequestRegistry &r, ShortcutUi &u,
          QindaQt::Services::Shortcuts::QtShortcutTransport &n,
          QDBusConnection bus)
      : adaptor(owner), requests(r), ui(u), native(n), sessions(bus, r),
        approvals(bus) {
    QObject::connect(&sessions, &ShortcutSessions::retired, &adaptor,
                     [this](const QString &path) {
                       const auto old = bindings.take(path);
                       const auto component = componentFor(path);
                       for (const auto &binding : old)
                         native.unregisterBinding(component, binding.id);
                     });
    // Display loss or a replaced native authority really ends every session.
    QObject::connect(&ui, &ShortcutUi::authorityLost, &adaptor,
                     [this] { sessions.clear(); });
    QObject::connect(
        &native,
        &QindaQt::Services::Shortcuts::QtShortcutTransport::authorityLost,
        &adaptor, [this] { sessions.clear(); });
    const auto activated = [this](bool press, const QString &component,
                                  const QString &action, quint64 timestamp) {
      for (auto it = bindings.cbegin(); it != bindings.cend(); ++it) {
        if (componentFor(it.key()) != component || !sessions.live(it.key()))
          continue;
        const bool bound = std::any_of(it->cbegin(), it->cend(),
                                       [&action](const ShortcutDraft &draft) {
                                         return draft.id == action;
                                       });
        if (!bound)
          continue;
        // A locked session suppresses presses; the binding itself survives.
        if (!press || ui.admitted()) {
          if (press)
            Q_EMIT adaptor.Activated(QDBusObjectPath(it.key()), action,
                                     timestamp, {});
          else
            Q_EMIT adaptor.Deactivated(QDBusObjectPath(it.key()), action,
                                       timestamp, {});
          return;
        }
      }
    };
    QObject::connect(
        &native, &QindaQt::Services::Shortcuts::QtShortcutTransport::activated,
        &adaptor, [activated](const QString &c, const QString &a, quint64 t) {
          activated(true, c, a, t);
        });
    QObject::connect(
        &native,
        &QindaQt::Services::Shortcuts::QtShortcutTransport::deactivated,
        &adaptor, [activated](const QString &c, const QString &a, quint64 t) {
          activated(false, c, a, t);
        });
    QObject::connect(
        &ui, &ShortcutUi::completed, &adaptor,
        [this](RequestToken token, RequestResponse response,
               const QJsonObject &results) {
          const auto found = pending.constFind(token);
          if (found == pending.cend() || !found->asked)
            return;
          const auto request = found.value();
          if (!usable(request.path, token) || !ui.admitted())
            response = RequestResponse::Failed;
          const auto selected =
              response == RequestResponse::Success
                  ? shortcutSelection(request.offered, results)
                  : std::nullopt;
          if (response == RequestResponse::Success && !selected)
            response = RequestResponse::Failed;
          if (response == RequestResponse::Success &&
              !apply(request.path, *selected))
            response = RequestResponse::Failed;
          if (response == RequestResponse::Success)
            approvals.remember(request.app,
                               shortcutApproval(request.identity,
                                                request.requested, *selected),
                               request.rowExists);
          complete(token, response, selected.value_or(ShortcutDrafts{}));
        });
  }
  bool usable(const QString &path, RequestToken token) const {
    return sessions.live(path) && requests.live(token) && native.available();
  }
  void complete(RequestToken token, RequestResponse response,
                const ShortcutDrafts &selected) {
    const auto found = pending.find(token);
    if (found == pending.end())
      return;
    const QString path = found->path;
    pending.erase(found);
    if (auto *entry = sessions.entry(path)) {
      entry->pending = 0;
      if (response == RequestResponse::Success)
        entry->phase = ShortcutSessionPhase::Bound;
    }
    requests.finish(token, response,
                    response == RequestResponse::Success ? publication(selected)
                                                         : QVariantMap{});
    if (response == RequestResponse::Success)
      Q_EMIT adaptor.ShortcutsChanged(QDBusObjectPath(path),
                                      shortcutDescriptions(selected));
  }
  // AGENT-CONTRACT (ADR-0446): the same app offering the same set binds the
  // keys the user already allowed without asking; anything else asks, with
  // unchanged rows prefilled. A remembered bind shows nothing, so it needs
  // only a live session display, not an unlocked one.
  void resolved(RequestToken token, const ShortcutApprovalStore::Found &found) {
    auto it = pending.find(token);
    if (it == pending.end() || it->asked)
      return;
    it->rowExists = found.rowExists;
    if (!usable(it->path, token) || !ui.sessionLive()) {
      complete(token, RequestResponse::Failed, {});
      return;
    }
    if (found.approval) {
      const auto path = it->path;
      if (const auto remembered =
              rememberedSelection(it->requested, *found.approval)) {
        if (apply(path, *remembered)) {
          complete(token, RequestResponse::Success, *remembered);
          return;
        }
        // A conflicting key (another app took it) falls back to asking.
        // apply() may have closed the session and retired this request.
        it = pending.find(token);
        if (it == pending.end())
          return;
        if (!usable(path, token)) {
          complete(token, RequestResponse::Failed, {});
          return;
        }
      }
      it->offered = prefilledDrafts(it->offered, it->requested, *found.approval);
    }
    if (!ui.admitted()) {
      complete(token, RequestResponse::Failed, {});
      return;
    }
    it->asked = true;
    ui.ask(token, shortcutFrame(it->app, it->parent, componentFor(it->path),
                                it->offered));
  }
  bool apply(const QString &path, const ShortcutDrafts &selected) {
    const auto component = componentFor(path);
    const auto previous = bindings.value(path);
    QStringList changed;
    for (const auto &draft : selected) {
      QindaQt::Services::Shortcuts::Binding binding;
      binding.component = component;
      binding.action = draft.id;
      binding.description = draft.description;
      if (!draft.key.isEmpty())
        binding.keys = {draft.key};
      if (!native.registerBinding(binding, true)) {
        for (const auto &id : changed)
          native.unregisterBinding(component, id);
        bool restored = true;
        for (const auto &old : previous) {
          binding.action = old.id;
          binding.description = old.description;
          binding.keys = old.key.isEmpty() ? QList<QKeySequence>{}
                                           : QList<QKeySequence>{old.key};
          if (!native.registerBinding(binding, true))
            restored = false;
        }
        if (!restored)
          sessions.close(path);
        return false;
      }
      changed.append(draft.id);
    }
    for (const auto &old : previous)
      if (!changed.contains(old.id))
        native.unregisterBinding(component, old.id);
    bindings.insert(path, selected);
    return true;
  }
  RequestToken begin(const QDBusMessage &call, const QString &handle,
                     const QString &path, const QString &app) {
    const auto slot = std::make_shared<RequestToken>(0);
    const auto token = requests.begin(
        call, handle, app,
        [this, slot, path](RequestResponse response) {
          pending.remove(*slot);
          ui.cancel(*slot);
          auto *entry = sessions.entry(path);
          if (entry && entry->pending == *slot)
            entry->pending = 0;
          // AGENT-GUARD (ADR-0446): a failed request (an editor closed by a
          // lock, an unanswered prompt, a refused re-bind) ends only a
          // session that never bound. Closing a bound one here dropped
          // working shortcuts the app was never told to re-create.
          if (response == RequestResponse::Failed && entry &&
              entry->phase != ShortcutSessionPhase::Bound)
            sessions.close(path);
        },
        100000);
    *slot = token;
    return token;
  }
};
GlobalShortcutsAdaptor::GlobalShortcutsAdaptor(
    QObject &host, RequestRegistry &requests, ShortcutUi &ui,
    QindaQt::Services::Shortcuts::QtShortcutTransport &native,
    QDBusConnection bus)
    : QDBusAbstractAdaptor(&host),
      d(std::make_unique<Private>(*this, requests, ui, native,
                                  std::move(bus))) {
  registerShortcutWire();
}
GlobalShortcutsAdaptor::~GlobalShortcutsAdaptor() { d->sessions.clear(); }
quint32 GlobalShortcutsAdaptor::CreateSession(const QDBusObjectPath &handle,
                                              const QDBusObjectPath &session,
                                              const QString &app,
                                              const QVariantMap &options,
                                              const QDBusMessage &call,
                                              QVariantMap &results) {
  results.clear();
  const auto token = d->begin(call, handle.path(), session.path(), app);
  if (!token)
    return 2;
  // A session shows nothing, so a locked screen does not refuse it: an app
  // restarted behind the lock screen must still get its shortcuts back.
  if (!requestOptions(options,handle.path(),session.path()) || !d->ui.sessionLive() || !d->native.available() ||
      !d->sessions.create(call, handle.path(), session.path(), app)) {
    d->requests.finish(token, RequestResponse::Failed);
    return 2;
  }
  d->requests.finish(token, RequestResponse::Success,
                     {{"session_id", session.path().section('/', -1)}});
  return 2;
}
quint32 GlobalShortcutsAdaptor::BindShortcuts(const QDBusObjectPath &handle,
                                              const QDBusObjectPath &session,
                                              const PortalShortcuts &shortcuts,
                                              const QString &parent,
                                              const QVariantMap &options,
                                              const QDBusMessage &call,
                                              QVariantMap &results) {
  results.clear();
  auto *entry = d->sessions.entry(session.path());
  const QString app = entry ? entry->app : QString();
  const auto token = d->begin(call, handle.path(), session.path(), app);
  if (!token)
    return 2;
  if (!entry || !d->sessions.authenticated(call, session.path(), app) ||
      !d->sessions.requestMatches(session.path(), handle.path()) ||
      entry->pending || !requestOptions(options,handle.path()) || !d->ui.sessionLive() ||
      !d->native.available() || parent.size() > 2048) {
    d->requests.finish(token, RequestResponse::Failed);
    return 2;
  }
  const auto requested = shortcutDrafts(shortcuts);
  if (!requested) {
    d->requests.finish(token, RequestResponse::Failed);
    return 2;
  }
  auto offered = *requested;
  const auto previous = d->bindings.value(session.path());
  for (auto &draft : offered)
    for (const auto &old : previous)
      if (draft.id == old.id)
        draft.key = old.key;
  entry->pending = token;
  const auto identity = shortcutApprovalIdentity(app, session.path());
  d->pending.insert(token, {session.path(), app, parent, identity, *requested,
                            offered});
  d->approvals.lookup(app, identity,
                      [p = d.get(), token](const ShortcutApprovalStore::Found &found) {
                        p->resolved(token, found);
                      });
  return 2;
}
quint32 GlobalShortcutsAdaptor::ListShortcuts(const QDBusObjectPath &handle,
                                              const QDBusObjectPath &session,
                                              const QDBusMessage &call,
                                              QVariantMap &results) {
  results.clear();
  auto *entry = d->sessions.entry(session.path());
  const QString app = entry ? entry->app : QString();
  const auto token = d->begin(call, handle.path(), session.path(), app);
  if (!token)
    return 2;
  if (!entry || !d->sessions.authenticated(call, session.path(), app) ||
      !d->sessions.requestMatches(session.path(), handle.path()) ||
      !d->native.available()) {
    d->requests.finish(token, RequestResponse::Failed);
    return 2;
  }
  d->requests.finish(token, RequestResponse::Success,
                     publication(d->bindings.value(session.path())));
  return 2;
}
} // namespace QindaQt::Services::Portal

// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service.h"
#include "daemon_log.h"
#include <QTimer>
#include <QUuid>
#include <QCoreApplication>
#include <QScopeGuard>
namespace qindaqt::keyring::service {
QString SecretService::addPrompt(Prompt prompt) {
    prompt.requester = identifyRequester(bus_, prompt.owner);
    prompt.context = admitPromptContext(reasons_, prompt.requester);
    // A queued portal request has not unlocked anything to restore on cancel.
    if (prompt.action == "portal-unlock") prompt.relockOnCancel = false;
    int owned = 0;
    for (const auto &[path,p] : prompts_) { (void)path; if (p.owner == prompt.owner) ++owned; }
    if (prompts_.size() >= 32 || owned >= 4) throw std::runtime_error("Prompt limit");
    const auto path = QString(Root) + "/prompt/p" + QUuid::createUuid().toString(QUuid::Id128);
    prompts_.emplace(path,std::move(prompt));
    QTimer::singleShot(300000,this,[this,path] {
        guardedCallback("prompt expiry failed",[&] { finishPrompt(path,true); });
    });
    return path;
}
void SecretService::finishPrompt(const QString &path, bool dismissed) {
    const auto found = prompts_.find(path); if (found == prompts_.end()) return;
    auto p = std::move(found->second); prompts_.erase(found);
    promptsProvider_.cancel(p.ticket);
    // AGENT-GUARD (ADR-0467): relockOnCancel is set only at the moment this prompt's own
    // password turned a locked collection into an unlocked one, so cancelling restores
    // that state and nothing else. A collection that was unlocked by someone else in the
    // meantime is not ours to lock, and one that merged away no longer exists:
    // CollectionRepository::lock throws for a missing ID, which must never escape here.
    const auto relock = [this](const Prompt &prompt) {
        if (!prompt.relockOnCancel || prompt.collections.isEmpty()) return;
        const auto id = prompt.collections.first();
        if (!repository_.find(id) || repository_.locked(id)) return;
        repository_.lock(id); notifyCollectionState(id);
    };
    if (dismissed) relock(p);
    QVariant result = p.action == "create"
        ? QVariant::fromValue(p.completed.isEmpty() ? objectPath() : p.completed.first())
        : QVariant::fromValue(p.completed);
    QByteArray portalBytes;bool portalFailure=false;
    auto scrubPortal=qScopeGuard([&] {wipe(portalBytes);});
    if(p.action.startsWith("portal-")) {
        try {
            if(!dismissed) {
                if(!portalCaller(p.owner)) throw std::runtime_error("Portal authority unavailable");
                auto pages=portalSecret(p.portalApplication);
                portalBytes=QByteArray(reinterpret_cast<const char *>(pages.bytes().data()),static_cast<qsizetype>(pages.size()));
                if(!portalCaller(p.owner) || !nativeDisclosureAllowed()) throw std::runtime_error("Portal authority unavailable");
            }
        } catch(const PersistenceError &) {dismissed=true;portalFailure=true;wipe(portalBytes);QCoreApplication::exit(1);}
          catch(const std::exception &) {dismissed=true;portalFailure=true;wipe(portalBytes);}
        if(portalFailure) relock(p);
        // AGENT-CONTRACT: native portal consumers correlate the original nonce,
        // retained daemon owner and prompt path. Standard Completed stays wire
        // compatible, but cannot distinguish cancellation from storage failure.
        auto receipt=QDBusMessage::createTargetedSignal(p.owner,Root,NativeInterface,"PortalPromptResult");
        receipt.setArguments({p.portalNonce,variantPath(path),portalFailure?2U:(dismissed?1U:0U),portalBytes});bus_.send(receipt);
        result=portalBytes;
    }
    if (p.action == "reveal") {
        WireSecret wire{objectPath(),{},{},"application/octet-stream"};
        try {
            if (!dismissed) {
                // AGENT-GUARD: publication checks independently admitted native
                // Unlocked, even when collection lock-on-screen policy is false.
                if(!nativeDisclosureAllowed()) throw std::runtime_error("Unavailable");
                const auto id = p.collections.first();
                const auto item = repository_.item(id,itemForPath(p.objects.first().path(),id));
                if (!item || repository_.locked(id)) throw std::runtime_error("Unavailable");
                wire = session(p.secretSession,p.owner).crypto.encode(objectPath(p.secretSession),
                    item->secret,QString::fromStdString(item->metadata.contentType));
            }
        } catch (const std::exception &) { dismissed = true;wipe(wire.value); }
        result = QVariant::fromValue(wire);
    }
    auto signal = QDBusMessage::createTargetedSignal(p.owner,path,"org.freedesktop.Secret.Prompt","Completed");
    signal.setArguments({dismissed,QVariant::fromValue(QDBusVariant(result))});
    bus_.send(signal);
    if (activePrompt_ == path) activePrompt_.clear();
    if (activePrompt_.isEmpty()) {
        QTimer::singleShot(0,this,[this] {
          guardedCallback("next prompt failed",[&] {
            if (!activePrompt_.isEmpty()) return;
            for (const auto &[next,prompt] : prompts_)
                if (prompt.running) { startPrompt(next); break; }
          });
        });
    }
}
void SecretService::startPrompt(const QString &path) {
    const auto initial = prompts_.find(path); if (initial == prompts_.end()) return;
    auto &initialPrompt = initial->second;
    // A request queued behind another prompt can find its premise gone: the default keyring
    // may exist by now (return it instead of creating a second one), or the collection it
    // wants to reveal from may have merged away. Settle that before asking for a password.
    if (answeredByExistingDefault(initialPrompt)) { finishPrompt(path,false); return; }
    if (initialPrompt.action == "reveal" && revealTargetGone(initialPrompt)) { finishPrompt(path,true); return; }
    // AGENT-CONTRACT (ADR-0467): the keyring never relocks by itself, so revealing an
    // item of an unlocked collection needs no second password. Native disclosure
    // policy (screen not locked) is still enforced; the prompt object and its
    // Completed signal stay so the Keyring1 wire shape is unchanged.
    if (initialPrompt.action == "reveal" && !initialPrompt.collections.isEmpty()
        && !repository_.locked(initialPrompt.collections.first()) && nativeDisclosureAllowed()) {
        finishPrompt(path,false); return;
    }
    if (initialPrompt.action == "unlock" || initialPrompt.action == "portal-unlock") {
        // A collection merged into the default while this prompt waited no longer exists.
        while (initialPrompt.next < initialPrompt.collections.size()
               && (!repository_.find(initialPrompt.collections.at(initialPrompt.next))
                   || !repository_.locked(initialPrompt.collections.at(initialPrompt.next)))) {
            const auto id = initialPrompt.collections.at(initialPrompt.next++);
            for (const auto &object : initialPrompt.objects)
                if (collectionForPath(object.path()) == id) initialPrompt.completed.append(object);
        }
        if (initialPrompt.next >= initialPrompt.collections.size()) { finishPrompt(path,false); return; }
    }
    // AGENT-GUARD: one authentication surface at a time. Waiting clients
    // recheck shared collection state after the active unlock, so one password
    // satisfies concurrent requests without competing for keyboard focus.
    if (!activePrompt_.isEmpty() && activePrompt_ != path) return;
    activePrompt_ = path;
    const auto requestedId = initialPrompt.action == "create" ? QString() : initialPrompt.collections.value(initialPrompt.next);
    const auto c = repository_.find(requestedId);
    PromptRequest request{initialPrompt.action=="portal-create"?QString("create"):initialPrompt.action=="portal-unlock"?QString("unlock"):initialPrompt.action,requestedId,(initialPrompt.action == "create" || initialPrompt.action == "portal-create" || initialPrompt.action == "confirm-delete") ? initialPrompt.label : c ? c->label : requestedId,initialPrompt.owner,{}, {}};
    describeRequester(request.metadata, initialPrompt.requester);
    describePromptContext(request.metadata, initialPrompt.context);
    request.metadata.operation = initialPrompt.action;
    request.metadata.application = initialPrompt.portalApplication;
    // Rate-limit admission globally in the repository; paced prompts avoid
    // bursts and keep private password bytes absent during the wait.
    QTimer::singleShot(550,this,[this,path,request] {
      guardedCallback("prompt start failed",[&] {
        const auto pending = prompts_.find(path); if (pending == prompts_.end()) return;
        // AGENT-GUARD: retain the requester captured at admission; a queued
        // request must not present a replacement executable as its initiator.
        if (pending->second.requester.started
            && !requesterUnchanged(bus_, pending->second.owner, pending->second.requester)) {finishPrompt(path,true);return;}
        if (answeredByExistingDefault(pending->second)) { finishPrompt(path,false); return; }
        if (pending->second.action == "reveal" && revealTargetGone(pending->second)) { finishPrompt(path,true); return; }
        if((pending->second.action=="reveal" || pending->second.action.startsWith("portal-")) && !nativeDisclosureAllowed()) {finishPrompt(path,true);return;}
        if ((pending->second.action == "unlock" || pending->second.action == "portal-unlock")
            && (!repository_.find(request.collection) || !repository_.locked(request.collection))) { startPrompt(path); return; }
        // ADR-0467 one password: while a sign-in hint is retained, the unlock dialog offers a
        // second field, "Your sign-in password". The helper then answers with a QKP1 frame
        // (keyring password, typed sign-in password, possibly empty), parsed below. The
        // daemon decides nothing from the hint itself: it re-keys only if the typed text
        // matches it (interactiveUnlockSucceeded).
        auto shown = request;
        const bool offered = adoption_.pendingFor(request.collection)
            && (pending->second.action == "unlock" || pending->second.action == "portal-unlock");
        shown.metadata.adoptsLoginPassword = offered;
        pending->second.ticket = promptsProvider_.begin(shown,[this,path,offered](SecureBuffer password,bool cancelled) {
            const auto found = prompts_.find(path); if (found == prompts_.end()) return;
            auto &p = found->second; p.ticket = 0;
            if (!requesterUnchanged(bus_, p.owner, p.requester)) {finishPrompt(path,true);return;}
            const std::size_t maximum = (p.action == "change-password" || offered) ? 8200 : 4096;
            if (cancelled || password.size() == 0 || password.size() > maximum) { finishPrompt(path,true); return; }
            SecureBuffer signIn; // The sign-in password typed in the adoption field; empty if none.
            try {
                if (offered) {
                    SecureBuffer keyringPassword;
                    if (!splitAdoptionFrame(password,keyringPassword,signIn)) { finishPrompt(path,true); return; }
                    password = std::move(keyringPassword);
                }
                if(p.action.startsWith("portal-") && (!nativeDisclosureAllowed() || !portalCaller(p.owner))) {finishPrompt(path,true);return;}
                if(p.action=="portal-create") {
                    if(repository_.find("login") || !repository_.alias("default").isEmpty()) {finishPrompt(path,true);return;}
                    const auto id=repository_.create("Login","default",password.bytes());
                    if(id!="login") {finishPrompt(path,true);return;}
                    notifyCollectionState(id);signal(Root,ServiceInterface,"CollectionCreated",{variantPath(collectionPath(id))});
                    changed(Root,ServiceInterface,properties(Root,ServiceInterface));finishPrompt(path,false);return;
                }
                if (p.action == "confirm-delete") {
                    const auto bytes = password.bytes();
                    const bool approved = bytes.size() == 4 && bytes[0]=='Q' && bytes[1]=='K' && bytes[2]=='O' && bytes[3]=='K';
                    password.clear();
                    const auto id = p.collections.first(), itemId = itemForPath(p.objects.first().path(),id);
                    const bool saved = approved && !repository_.locked(id) && repository_.erase(id,itemId);
                    if (saved) {
                        p.completed = p.objects;
                        signal(collectionPath(id),CollectionInterface,"ItemDeleted",{variantPath(p.objects.first().path())});
                    }
                    finishPrompt(path,!saved);return;
                }
                if (p.action == "change-password") { changePromptPassword(path,std::move(password));return; }
                if (p.action == "reveal" && (!nativeDisclosureAllowed() || !sessions_.contains(p.secretSession)
                    || sessions_.at(p.secretSession)->owner != p.owner)) { finishPrompt(path,true);return; }
                if (p.action == "create") {
                    if (answeredByExistingDefault(p)) { finishPrompt(path,false); return; }
                    const auto id = repository_.create(p.label,p.alias,password.bytes());
                    p.completed.append(objectPath(collectionPath(id)));
                    notifyCollectionState(id); // Newly created collections obey resident lock policy before disclosure.
                    signal(Root,ServiceInterface,"CollectionCreated",{variantPath(collectionPath(id))});
                    changed(Root,ServiceInterface,properties(Root,ServiceInterface));
                    finishPrompt(path,false);
                } else {
                    const auto id = p.collections.value(p.next);
                    const bool wasLocked = repository_.locked(id);
                    if (!repository_.unlock(id,password.bytes())) { finishPrompt(path,true); return; }
                    // Only a portal prompt that itself unlocked the collection may lock it again.
                    if (wasLocked && p.action == "portal-unlock") p.relockOnCancel = true;
                    notifyCollectionState(id);
                    interactiveUnlockSucceeded(id,password.bytes(),signIn.bytes());
                    signIn.clear();
                    for (const auto &object : p.objects)
                        if (collectionForPath(object.path()) == id) p.completed.append(object);
                    ++p.next;
                    if (p.action == "unlock") {
                        // AGENT-GUARD: a password authenticated for one
                        // collection can be retried against other locked
                        // collections, but each encrypted store must verify
                        // it independently. Never reprompt while that bounded
                        // fan-out still owns the secure password pages.
                        unlockRelated(id,std::move(password),[this,path] {
                            const auto resumed = prompts_.find(path);
                            if (resumed == prompts_.end()) return;
                            auto &prompt = resumed->second;
                            while (prompt.next < prompt.collections.size()
                                   && (!repository_.find(prompt.collections.at(prompt.next))
                                       || !repository_.locked(prompt.collections.at(prompt.next)))) {
                                const auto unlocked = prompt.collections.at(prompt.next++);
                                for (const auto &object : prompt.objects)
                                    if (collectionForPath(object.path()) == unlocked)
                                        prompt.completed.append(object);
                            }
                            if (prompt.next >= prompt.collections.size()) finishPrompt(path,false);
                            else startPrompt(path);
                        });
                    } else if (p.next >= p.collections.size()) finishPrompt(path,false);
                    else startPrompt(path);
                }
            } catch (const PersistenceError &) {
                finishPrompt(path,true); QCoreApplication::exit(1);
            } catch (const std::exception &) { finishPrompt(path,true); }
        });
      },[&] { finishPrompt(path,true); }); // A failed start must not leave this prompt active and block the queue.
    });
}
// ADR-0467: a queued create request is satisfied by the default keyring if one exists by now.
bool SecretService::answeredByExistingDefault(Prompt &prompt) {
    if (prompt.action != "create") return false;
    const auto existing = repository_.alias("default");
    if (existing.isEmpty() || !repository_.find(existing) || existing == QLatin1String("session")) return false;
    prompt.completed = {objectPath(collectionPath(existing))};
    return true;
}
// A reveal is hopeless once its collection merged away or its item is gone; refusing it up
// front avoids asking for a password that can no longer reveal anything.
bool SecretService::revealTargetGone(const Prompt &prompt) const {
    const auto id = prompt.collections.value(0);
    return !repository_.find(id) || itemForPath(prompt.objects.value(0).path(),id).isEmpty();
}
bool SecretService::promptMethod(const QDBusMessage &m) {
    const auto found = prompts_.find(m.path());
    if (found == prompts_.end() || found->second.owner != m.service()) {
        error(m,"org.freedesktop.DBus.Error.AccessDenied"); return true;
    }
    if (m.member() == "Dismiss" && m.signature().isEmpty()) {
        reply(m); finishPrompt(m.path(),true); return true;
    }
    if (m.member() == "Prompt" && m.signature() == "s" && m.arguments()[0].toString().size() <= 1024) {
        if (found->second.running) { error(m,"org.freedesktop.DBus.Error.Failed"); return true; }
        found->second.running = true; reply(m); startPrompt(m.path()); return true;
    }
    error(m,"org.freedesktop.DBus.Error.UnknownMethod"); return true;
}
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/services/keyring_client/qt_keyring_gateway.h>
#include "keyring_reply_validation.h"
#include <QDBusPendingCallWatcher>
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <QTimer>
#include <QUuid>
#include <QScopeGuard>
#include <cstring>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>
namespace QindaQt::Services::KeyringClient {
namespace p=qindaqt::keyring::protocol;
namespace {
constexpr auto Service="org.freedesktop.secrets";
constexpr auto Root="/org/freedesktop/secrets";
constexpr auto Native="org.qindaqt.Keyring1";
constexpr auto Secret="org.freedesktop.Secret.Service";
constexpr auto PromptInterface="org.freedesktop.Secret.Prompt";
QVariant path(const QString &v) { return QVariant::fromValue(QDBusObjectPath(v)); }
}
class QtKeyringGateway::Private {
public:
    Private(QtKeyringGateway &parentGateway,QDBusConnection b):q(parentGateway),bus(std::move(b)),
        watcher(Service,bus,QDBusServiceWatcher::WatchForOwnerChange,&parentGateway) {
        p::registerWireTypes();
        watcher.addWatchedService(Native);
        struct rlimit core{0,0};
        protectedProcess=setrlimit(RLIMIT_CORE,&core)==0 && prctl(PR_SET_DUMPABLE,0)==0;
        timeout.setSingleShot(true);
        QObject::connect(&timeout,&QTimer::timeout,&q,[this]{ fail("Keyring did not confirm the request"); });
        QObject::connect(&watcher,&QDBusServiceWatcher::serviceOwnerChanged,&q,[this](const QString &,const QString &,const QString &){ reset(); probe(); });
        bus.connect(QString(),"/org/freedesktop/DBus/Local","org.freedesktop.DBus.Local","Disconnected",&q,SLOT(disconnected()));
        QTimer::singleShot(0,&q,[this]{ probe(); });
    }
    using Reply=std::function<void(const QDBusMessage &)>;
    void call(const QString &destination,const QString &object,const QString &interface,
              const QString &member,const QVariantList &arguments,Reply reply) {
        const auto serial=generation;
        auto message=QDBusMessage::createMethodCall(destination,object,interface,member);
        message.setArguments(arguments);
        auto *pending=new QDBusPendingCallWatcher(bus.asyncCall(message,4000),&q);
        QObject::connect(pending,&QDBusPendingCallWatcher::finished,&q,[this,serial,reply=std::move(reply)](QDBusPendingCallWatcher *value){
            const auto response=value->reply();value->deleteLater();
            if(serial!=generation) return;
            if(response.type()!=QDBusMessage::ReplyMessage) { if(token) fail("Keyring did not confirm the request");return; }
            try { reply(response); } catch(const std::exception &) { fail("Invalid keyring response"); }
        });
    }
    void probe() {
        if(!protectedProcess || !bus.isConnected()) return;
        call("org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetNameOwner",{QString(Service)},[this](const QDBusMessage &m){
            if(m.signature()!="s" || m.arguments().size()!=1) return;
            const auto candidate=m.arguments()[0].toString();
            if(!candidate.startsWith(':') || candidate.size()>128) return;
            call("org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetConnectionUnixUser",{candidate},[this,candidate](const QDBusMessage &r){
                if(r.signature()!="u" || r.arguments().size()!=1 || r.arguments()[0].toUInt()!=geteuid()) return;
                // Unique bus names cannot be reused. Watcher was installed first;
                // every replacement invalidates this probe's generation.
                call("org.freedesktop.DBus","/org/freedesktop/DBus","org.freedesktop.DBus","GetNameOwner",{QString(Native)},[this,candidate](const QDBusMessage &nativeOwner){
                    if(nativeOwner.signature()!="s" || nativeOwner.arguments().size()!=1 || nativeOwner.arguments()[0].toString()!=candidate) return;
                    owner=candidate;
                    bus.connect(owner,Root,Native,"CollectionStateChanged",&q,SLOT(collectionStateChanged(QDBusObjectPath,bool,bool,QDBusMessage)));
                    bus.connect(owner,Root,Native,"PolicyStateChanged",&q,SLOT(policyStateChanged(QVariantMap,QDBusMessage)));
                    bus.connect(owner,Root,Native,"PolicyStateReceipt",&q,SLOT(policyStateReceipt(QString,QVariantMap,QDBusMessage)));
                    bus.connect(owner,Root,Native,"MetadataReceipt",&q,SLOT(metadataReceipt(QString,QString,QDBusVariant,QDBusMessage)));
                    emit q.authorityChanged();
                });
            });
        });
    }
    void closeSession() {
        if(!session.isEmpty() && !owner.isEmpty()) {
            auto message=QDBusMessage::createMethodCall(owner,session,"org.freedesktop.Secret.Session","Close");
            bus.send(message);
        }
        session.clear();
    }
    void unwatchPrompt() {
        if(!prompt.isEmpty()) bus.disconnect(owner,prompt,PromptInterface,"Completed",&q,SLOT(promptCompleted(bool,QDBusVariant,QDBusMessage)));
        prompt.clear();
    }
    void cancel() {
        const bool pending=token || !prompt.isEmpty() || !session.isEmpty();
        if(!prompt.isEmpty() && !owner.isEmpty()) {
            auto message=QDBusMessage::createMethodCall(owner,prompt,PromptInterface,"Dismiss");bus.send(message);
        }
        unwatchPrompt();closeSession();timeout.stop();token=0;policyNonce.clear();metadataNonce.clear();policyNext={};
        if(pendingSecret) pendingSecret->clear();
        pendingSecret.reset();if(pending) ++generation;
    }
    void reset() { cancel();++generation;
        if(!owner.isEmpty()) {
            bus.disconnect(owner,Root,Native,"MetadataReceipt",&q,SLOT(metadataReceipt(QString,QString,QDBusVariant,QDBusMessage)));
            bus.disconnect(owner,Root,Native,"CollectionStateChanged",&q,SLOT(collectionStateChanged(QDBusObjectPath,bool,bool,QDBusMessage)));
            bus.disconnect(owner,Root,Native,"PolicyStateChanged",&q,SLOT(policyStateChanged(QVariantMap,QDBusMessage)));
            bus.disconnect(owner,Root,Native,"PolicyStateReceipt",&q,SLOT(policyStateReceipt(QString,QVariantMap,QDBusMessage)));
        }
        owner.clear();screenAvailable=false;screenLocked=true;emit q.authorityChanged(); }
    void fail(const QString &message) {
        if(!token) return;
        const auto id=token;cancel();emit q.actionFinished(id,false,message);
    }
    void done(bool confirmed,const QString &message={}) {
        const auto id=token;unwatchPrompt();closeSession();timeout.stop();token=0;policyNonce.clear();metadataNonce.clear();policyNext={};++generation;
        emit q.actionFinished(id,confirmed,message);
    }
    void watchPrompt(const QString &value) {
        if(!validObjectPath(value,"prompt")) { fail("Keyring requires an authenticated prompt");return; }
        prompt=value;
        if(!bus.connect(owner,prompt,PromptInterface,"Completed",&q,SLOT(promptCompleted(bool,QDBusVariant,QDBusMessage)))) { fail("Prompt unavailable");return; }
        // AGENT-CONTRACT: match the daemon's bounded queue/review lifetime
        // (ADR-0432); the ordinary 45-second RPC deadline is too short to read
        // a credential request. Owner loss and explicit cancellation still win.
        timeout.start(300000);
        call(owner,prompt,PromptInterface,"Prompt",{QString()},[](const QDBusMessage &){});
    }
    void begin(quint64 id,Request request,const QString &object,const QString &label) {
        if(!id) return;
        if(token || owner.isEmpty()) { QTimer::singleShot(0,&q,[this,id]{emit q.actionFinished(id,false,"Keyring unavailable or busy");});return; }
        if(request!=Request::Collections && request!=Request::Create && !validObjectPath(object,"collection")) {
            QTimer::singleShot(0,&q,[this,id]{emit q.actionFinished(id,false,"Invalid keyring object");});return;
        }
        if(label.contains(QChar(0)) || label.toUtf8().size()>1024 || (request==Request::Create && label.trimmed().isEmpty())) {
            QTimer::singleShot(0,&q,[this,id]{emit q.actionFinished(id,false,"Invalid collection label");});return;
        }
        if(request==Request::Reveal && (!screenAvailable || screenLocked)) {
            QTimer::singleShot(0,&q,[this,id]{emit q.actionFinished(id,false,"Unlock the screen before revealing or copying secrets");});return;
        }
        token=id;kind=request;timeout.start(45000);
        if(kind==Request::Collections || kind==Request::Items) {
            metadataNonce=QUuid::createUuid().toString(QUuid::WithoutBraces);
            call(owner,Root,Native,"RequestMetadata",{metadataNonce,kind==Request::Collections?QString("collections"):QString("items"),path(kind==Request::Collections?QString("/"):object)},[](const QDBusMessage &){});return;
        }
        if(kind==Request::Reveal) {
            call(owner,Root,Secret,"OpenSession",{QString("plain"),QVariant::fromValue(QDBusVariant(QString()))},[this,object](const QDBusMessage &m){
                if(m.signature()!="vo" || m.arguments().size()!=2) throw std::runtime_error("Session");
                const auto output=p::argument<QDBusVariant>(m.arguments()[0]).variant();
                if(output.metaType()!=QMetaType::fromType<QString>() || !output.toString().isEmpty()) throw std::runtime_error("Session");
                session=p::argument<QDBusObjectPath>(m.arguments()[1]).path();
                if(!validObjectPath(session,"session")) throw std::runtime_error("Session");
                nativePrompt("ReadSecretWithPrompt",{path(object),path(session)});
            });return;
        }
        if(kind==Request::ChangePassword || kind==Request::Delete) {
            nativePrompt(kind==Request::Delete?"DeleteItemWithPrompt":"ChangePasswordWithPrompt",{path(object)});return;
        }
        if(kind==Request::Create) {
            // AGENT-CONTRACT (ADR-0467): the daemon holds exactly one persistent keyring. A
            // reply naming an existing collection with no prompt means it already exists
            // and nothing was created; only a first-run daemon answers with a prompt.
            const QVariantMap properties{{"org.freedesktop.Secret.Collection.Label",label}};
            call(owner,Root,Secret,"CreateCollection",{properties,QString("default")},[this](const QDBusMessage &m){
                if(m.signature()!="oo" || m.arguments().size()!=2) throw std::runtime_error("Prompt required");
                const auto existing=p::argument<QDBusObjectPath>(m.arguments()[0]).path();
                const auto promptPath=p::argument<QDBusObjectPath>(m.arguments()[1]).path();
                if(existing!="/") {
                    if(promptPath!="/" || !validObjectPath(existing,"collection")) throw std::runtime_error("Prompt required");
                    done(true,"Keyring already exists");return;
                }
                watchPrompt(promptPath);
            });return;
        }
        call(owner,Root,Secret,kind==Request::Lock?"Lock":"Unlock",{QVariant::fromValue(p::Paths{QDBusObjectPath(object)})},[this,object](const QDBusMessage &m){
            if(m.signature()!="aoo" || m.arguments().size()!=2) throw std::runtime_error("Lock");
            const auto completed=p::argument<p::Paths>(m.arguments()[0]);
            const auto value=p::argument<QDBusObjectPath>(m.arguments()[1]).path();
            if(value=="/") done(completed.contains(QDBusObjectPath(object)),"Keyring state confirmed");
            else watchPrompt(value);
        });
    }
    void metadata(const QString &nonce,const QString &value,const QDBusVariant &wire,const QDBusMessage &message) {
        if(!token || metadataNonce.isEmpty() || nonce!=metadataNonce || message.service()!=owner || message.signature()!="ssv" || !liveOwner()) return;
        if((kind!=Request::Collections && kind!=Request::Items) || value!=(kind==Request::Collections?QString("collections"):QString("items"))) return;
        metadataNonce.clear();
        const auto rows=kind==Request::Collections?validateCollections(p::argument<QVariantMap>(wire.variant())):validateItems(p::argument<p::MetadataRows>(wire.variant()));
        auto publish=[this,rows] {
            if(!token || !liveOwner()) {fail("Keyring unavailable");return;}
            const auto completedToken=token;token=0;timeout.stop();++generation;emit q.rowsReady(completedToken,rows);
        };
        if(kind==Request::Collections) requestPolicy(std::move(publish));else publish();
    }
    bool liveOwner() const {
        if(owner.isEmpty() || !bus.isConnected() || !bus.interface()) return false;
        const auto native=bus.interface()->serviceOwner(Native),service=bus.interface()->serviceOwner(Service);
        const auto uid=bus.interface()->serviceUid(owner);
        return native.isValid() && service.isValid() && native.value()==owner && service.value()==owner && uid.isValid() && uid.value()==geteuid();
    }
    void requestPolicy(std::function<void()> next) {
        policyNonce=QUuid::createUuid().toString(QUuid::WithoutBraces);policyNext=std::move(next);
        // AGENT-GUARD: Qt RPC replies do not prove sender. Only the targeted
        // retained-owner receipt for this fresh nonce admits positive policy.
        call(owner,Root,Native,"RequestPolicyState",{policyNonce},[](const QDBusMessage &){});
    }
    void receipt(const QString &nonce,const QVariantMap &state,const QDBusMessage &message) {
        if(!token || policyNonce.isEmpty() || nonce!=policyNonce || message.service()!=owner || message.signature()!="sa{sv}" || !liveOwner()) return;
        policyNonce.clear();auto next=std::move(policyNext);
        policy(state);if(token && next) next();
    }
    void policy(const QVariantMap &wire) {
        const auto value=validatePolicy(wire);screenAvailable=value.value("ScreenLockAvailable").toBool();screenLocked=value.value("ScreenLocked").toBool();
        if(!screenAvailable || screenLocked) {
            // AGENT-GUARD: the gateway owns retirement, even without a model.
            // Unknown/locked invalidates native disclosure independently of the
            // collection-lock preference and fences every later prompt reply.
            if(token && kind==Request::Reveal) fail("Unlock the screen before revealing or copying secrets");
            emit q.secretsInvalidated();
        }
        emit q.policyChanged(value);
    }
    void nativePrompt(const QString &member,const QVariantList &args) {
        call(owner,Root,Native,member,args,[this](const QDBusMessage &m){
            if(m.signature()!="o" || m.arguments().size()!=1) throw std::runtime_error("Prompt");
            watchPrompt(p::argument<QDBusObjectPath>(m.arguments()[0]).path());
        });
    }
    void completed(bool dismissed,const QDBusVariant &result,const QDBusMessage &message) {
        if(!token || message.service()!=owner || message.path()!=prompt) return;
        if(dismissed) { done(false,"Keyring did not confirm the change");return; }
        if(kind!=Request::Reveal) {
            // A durable daemon acknowledgement is required. This never treats
            // prompt cancellation, transport loss or uncertain save as success.
            const auto value=result.variant();
            bool confirmed=false;
            if(kind==Request::Create) confirmed=validObjectPath(p::argument<QDBusObjectPath>(value).path(),"collection");
            else {
                const auto objects=p::argument<p::Paths>(value);
                confirmed=objects.size()==1 && validObjectPath(objects.first().path(),"collection");
            }
            done(confirmed,confirmed?"Keyring confirmed the change":"Invalid keyring acknowledgement");return;
        }
        try {
            auto wire=p::argument<p::WireSecret>(result.variant());
            const auto wipeWire=qScopeGuard([&wire]{p::wipe(wire.value);});
            if(!screenAvailable || screenLocked || wire.session.path()!=session || !wire.parameters.isEmpty() || wire.value.size()>1024*1024 || wire.contentType.toUtf8().size()>128 || wire.contentType.contains(QChar(0)))
                throw std::runtime_error("Secret");
            auto bytes=std::make_shared<qindaqt::keyring::SecureBuffer>(static_cast<std::size_t>(wire.value.size()));
            if(!wire.value.isEmpty()) std::memcpy(bytes->bytes().data(),wire.value.constData(),bytes->size());
            p::wipe(wire.value);
            // AGENT-GUARD: requery the pinned daemon before publishing a
            // pre-lock prompt reply. Its native observer rechecks live lineage.
            const auto contentType=wire.contentType;
            pendingSecret=bytes;
            unwatchPrompt();closeSession();
            requestPolicy([this,bytes=std::move(bytes),contentType]() mutable {
                if(!token) return;
                if(!screenAvailable || screenLocked) { fail("Unlock the screen before revealing or copying secrets");return; }
                const auto id=token;timeout.stop();token=0;++generation;pendingSecret.reset();
                emit q.secretReady(id,std::move(bytes),contentType);
            });
        } catch(const std::exception &) { fail("Secret unavailable"); }
    }
    QtKeyringGateway &q;
    QDBusConnection bus;
    QDBusServiceWatcher watcher;
    QTimer timeout;
    QString owner,prompt,session,policyNonce,metadataNonce;
    std::function<void()> policyNext;
    // AGENT-GUARD: cancel wipes decoded bytes waiting for the final live-policy
    // readback immediately, even while its asynchronous callback still exists.
    std::shared_ptr<qindaqt::keyring::SecureBuffer> pendingSecret;
    quint64 token=0,generation=1;
    Request kind=Request::Collections;
    bool protectedProcess=false,screenAvailable=false,screenLocked=true;
};
QtKeyringGateway::QtKeyringGateway(QDBusConnection bus,QObject *parent):KeyringGateway(parent),d(std::make_unique<Private>(*this,std::move(bus))) {}
QtKeyringGateway::~QtKeyringGateway(){d->cancel();}
bool QtKeyringGateway::available() const {return !d->owner.isEmpty();}
void QtKeyringGateway::request(quint64 token,Request kind,const QString &path,const QString &label){d->begin(token,kind,path,label);}
void QtKeyringGateway::cancel(){d->cancel();}
void QtKeyringGateway::promptCompleted(bool dismissed,const QDBusVariant &value,const QDBusMessage &message){d->completed(dismissed,value,message);}
void QtKeyringGateway::disconnected(){d->reset();}
void QtKeyringGateway::metadataReceipt(const QString &nonce,const QString &kind,const QDBusVariant &rows,const QDBusMessage &message){
    try {d->metadata(nonce,kind,rows,message);} catch(const std::exception &) {d->fail("Invalid keyring metadata");}
}
void QtKeyringGateway::policyStateReceipt(const QString &nonce,const QVariantMap &state,const QDBusMessage &message){
    try {d->receipt(nonce,state,message);} catch(const std::exception &) {d->reset();d->probe();}
}
void QtKeyringGateway::policyStateChanged(const QVariantMap &state,const QDBusMessage &message){
    if(message.service()!=d->owner || message.signature()!="a{sv}" || !d->liveOwner()) return;
    try {d->policy(state);} catch(const std::exception &) {d->reset();d->probe();}
}
void QtKeyringGateway::collectionStateChanged(const QDBusObjectPath &object,bool locked,bool authenticated,const QDBusMessage &message){
    if(message.service()!=d->owner || !validObjectPath(object.path(),"collection")) return;
    if(locked || !authenticated) emit secretsInvalidated();
    emit metadataChanged();
}
}

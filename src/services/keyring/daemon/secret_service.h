// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "collection_repository.h"
#include "session_crypto.h"
#include "prompt_provider.h"
#include "requester_identity.h"
#include "lock_policy.h"
#include "login_password_adoption.h"
#include "prompt_context.h"
#include <QPointer>
#include <QDBusVirtualObject>
#include <QDBusConnection>
#include <QDBusMessage>
#include <map>
#include <set>
#include <functional>

namespace qindaqt::keyring::service {
struct Session { QString owner; SessionCrypto crypto; };
struct Prompt {
    RequesterIdentity requester;
    PromptContext context;
    QString owner, action, label, alias;
    QStringList collections;
    Paths objects, completed;
    qsizetype next = 0;
    quint64 ticket = 0;
    bool running = false, relockOnCancel = false;
    QString secretSession, portalApplication, portalNonce;
};
class SecretService final : public QDBusVirtualObject {
    Q_OBJECT
public:
    SecretService(CollectionRepository &, PromptProvider &, QDBusConnection, QObject *parent = nullptr);
    QString introspect(const QString &path) const override;
    bool handleMessage(const QDBusMessage &, const QDBusConnection &) override;
    void notifyCollectionState(const QString &id);
    // Borrows same-thread QObject, auto-fenced on destruction. Native reveal
    // remains unavailable without this independently admitted observer.
    void observeLockPolicy(KeyringLockPolicy *);
    void unlockRelated(const QString &authenticatedId, SecureBuffer password,
                       std::function<void()> completed = {});
    void cancelRelatedUnlock();
    // ADR-0467 one keyring: when the default and another persistent collection are
    // unlocked, write the encrypted backup and merge. Safe to call at any time.
    void mergeUnlockedCollections();
    // ADR-0467 one password: the control path hands over a sign-in token the default
    // collection rejected. It is only a hint (never trusted, see ControlServer); ownership
    // moves in; see LoginPasswordAdoption.
    void retainRejectedLoginToken(const QString &collectionId, SecureBuffer token);
    void retireLoginTokenFor(const QString &collectionId);
    void discardLoginToken();
    QString collectionPath(const QString &id) const;
    QString itemPath(const QString &id, const QString &item) const;
    QString collectionForPath(const QString &path) const;
private Q_SLOTS:
    void ownerLost(const QString &name, const QString &oldOwner, const QString &newOwner);
private:
    bool serviceMethod(const QDBusMessage &);
    bool collectionMethod(const QDBusMessage &, const QString &id);
    bool itemMethod(const QDBusMessage &, const QString &id, const QString &item);
    bool propertyMethod(const QDBusMessage &);
    bool nativeMethod(const QDBusMessage &);
    QVariantMap collectionMetadata();
    protocol::MetadataRows itemMetadata(const QString &collectionPath);
    bool metadataMethod(const QDBusMessage &);
    bool nativeItemMethod(const QDBusMessage &);
    bool consolidationMethod(const QDBusMessage &);
    bool reasonMethod(const QDBusMessage &);
    bool portalMethod(const QDBusMessage &);
    bool portalCaller(const QString &) const;
    SecureBuffer portalSecret(const QString &app);
    void changePromptPassword(const QString &,SecureBuffer);
    bool promptMethod(const QDBusMessage &);
    void startPrompt(const QString &path);
    void finishPrompt(const QString &path, bool dismissed);
    void continueRelatedUnlock(quint64 generation);
    bool nativeDisclosureAllowed() const;
    void publishConsolidation(const QString &targetId, const std::set<std::string> &existing,
                              const QStringList &retired);
    void interactiveUnlockSucceeded(const QString &id, std::span<const unsigned char> keyringPassword,
                                    std::span<const unsigned char> typedSignIn);
    void armLoginAdoption(quint64 generation, int attempt);
    bool answeredByExistingDefault(Prompt &prompt);
    bool revealTargetGone(const Prompt &prompt) const;
    QString addPrompt(Prompt prompt);
    Session &session(const QString &path, const QString &owner);
    bool exists(const QString &path) const;
    QString itemForPath(const QString &path, const QString &id) const;
    Paths paths(const QString &id, const SearchResult &result) const;
    QVariantMap properties(const QString &path, const QString &interface) const;
    void reply(const QDBusMessage &, const QVariantList &arguments = {});
    void error(const QDBusMessage &, const QString &name);
    void changed(const QString &path, const QString &interface, const QVariantMap &properties);
    void signal(const QString &path, const QString &interface, const QString &name, const QVariantList &arguments);
    CollectionRepository &repository_;
    PromptProvider &promptsProvider_;
    QDBusConnection bus_;
    std::map<QString, std::unique_ptr<Session>> sessions_;
    std::map<QString, Prompt> prompts_;
    ReasonRegistry reasons_;
    QString activePrompt_;
    QString sessionOwner_;
    QPointer<KeyringLockPolicy> lockPolicy_;
    int pendingRekeys_ = 0;
    bool merging_ = false, mergeSkipLogged_ = false;
    LoginPasswordAdoption adoption_;
    SecureBuffer relatedPassword_;
    QStringList relatedCollections_;
    std::function<void()> relatedCompleted_;
    quint64 relatedGeneration_ = 0;
};
inline QDBusObjectPath objectPath(const QString &path = "/") { return QDBusObjectPath(path); }
inline QVariant variantPath(const QString &path = "/") { return QVariant::fromValue(objectPath(path)); }
constexpr auto Root = "/org/freedesktop/secrets";
constexpr auto ServiceInterface = "org.freedesktop.Secret.Service";
constexpr auto CollectionInterface = "org.freedesktop.Secret.Collection";
constexpr auto ItemInterface = "org.freedesktop.Secret.Item";
constexpr auto NativeInterface = "org.qindaqt.Keyring1";
}

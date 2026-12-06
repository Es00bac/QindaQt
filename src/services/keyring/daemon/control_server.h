// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "collection_repository.h"
#include <QSocketNotifier>
#include <QObject>
#include <functional>
#include <map>
namespace qindaqt::keyring::service {
// Native/PAM seam, one bounded frame per connection. Peers must be euid,
// passwords reside in secure receive pages, never argv/env/files. No creation.
// QKR1/op/u8-ID-length/u16-old-length/u16-new-length, then ID/old/new bytes;
// lengths network byte order, ops 1 unlock, 2 authenticated rekey, 3 lock.
// Response QKR1 + u8 (0 acknowledged, 1 rejected). Rekey authenticates old
// password first. No response succeeds on uncertain persistence (ADR-0296).
class ControlServer final : public QObject {
    Q_OBJECT
public:
    ControlServer(QString runtimeDirectory, CollectionRepository &, int activatedFd = -1,
                  QObject *parent = nullptr);
    ~ControlServer() override;
    // Called only after a successful authenticated unlock; the receiver owns
    // the moved, locked-page copy and may try it against other collections.
    void setUnlockObserver(std::function<void(const QString &, SecureBuffer)> observer);
    // ADR-0467 one password. Called for an op-1 unlock that the DEFAULT collection
    // authentically rejected. The receiver owns the moved, locked-page copy of the
    // rejected sign-in token and may keep it only as a HINT.
    // AGENT-GUARD: any same-UID process can reach this socket, and there is no sound way to
    // tell the PAM helper from an impostor (the real helper is non-dumpable, so its
    // /proc/PID/exe is unreadable, and an exe path can be forged by exec). So nothing here
    // is trusted: a hint never changes a password by itself. It only makes the unlock prompt
    // ask the owner to type their sign-in password, and the keyring is re-keyed solely when
    // that typed text matches the hint (SecretService::interactiveUnlockSucceeded).
    void setRejectedTokenObserver(std::function<void(const QString &, SecureBuffer)> observer);
Q_SIGNALS:
    void collectionStateChanged(const QString &id);
    // Explicit lock (op 3) or a successful rekey (op 2): any retained sign-in
    // token no longer describes the keyring and must be wiped.
    void loginTokenInvalidated();
private:
    struct Client {
        int fd = -1;
        std::unique_ptr<QSocketNotifier> notifier;
        SecureBuffer frame{8262};
        std::size_t used = 0;
        ~Client();
    };
    void accept();
    void receive(quint64);
    void finish(quint64,bool);
    QString path_;
    PrivateDirectory runtime_;
    CollectionRepository &repository_;
    int listener_ = -1;
    bool ownsPath_ = false;
    std::unique_ptr<QSocketNotifier> notifier_;
    quint64 generation_ = 0;
    std::map<quint64,std::unique_ptr<Client>> clients_;
    std::function<void(const QString &, SecureBuffer)> unlockObserver_, rejectedObserver_;
};
}

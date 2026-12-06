// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusConnection>
#include <QDBusMessage>
#include <QString>
#include <QVariantList>

namespace qindaqt::keyring::ctl {
// Result of one keyring operation, separating "the service said no" from "no
// service to ask" so callers can use distinct exit statuses.
enum class Result { Ok, Refused, Unavailable };
struct DefaultCollection {
    Result result = Result::Unavailable;
    QString path;        // Empty when the service has no default collection.
    bool locked = true;
};
// Thin synchronous client for the standard Secret Service plus the native
// DeclareReason method (ADR-0467). Single-threaded: construct and use it on the
// thread that owns the QCoreApplication. The connection, and with it any
// declared reason, lives exactly as long as this object (or until exit).
class KeyringBus {
public:
    // `activate` lets a call start the keyring service when it is not running.
    // Read-only commands (status, lock) pass false: they must not spawn a daemon.
    explicit KeyringBus(bool activate);
    // True when the service accepted the reason. On false, `problem` says why in
    // one sentence (rejected text, or no service).
    bool declareReason(const QString &reason, QString &problem);
    DefaultCollection defaultCollection();
    // Unlock via the standard Unlock/Prompt path; waits for the prompt for at
    // most `promptTimeoutMs`. Ok only if the collection is unlocked afterwards.
    Result unlock(const QString &collectionPath, int promptTimeoutMs);
    // Lock every collection the service lists.
    Result lockAll();
private:
    QDBusMessage call(const QString &service, const QString &path, const QString &interface,
                      const QString &member, const QVariantList &arguments = {});
    static Result classify(const QDBusMessage &reply);
    QDBusConnection bus_;
    bool activate_;
};
}

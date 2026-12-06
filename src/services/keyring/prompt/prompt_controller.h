// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QString>
#include <qindaqt/services/keyring_protocol/prompt_metadata.h>
namespace qindaqt::keyring::service {
// One process/request. QML/framework text allocations cannot be promised locked
// or entirely wiped; explicit owned copies are wiped, fields clear, dump disabled,
// and the process exits immediately after approved pipe output (ADR-0296).
class PromptController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool creation MEMBER creation CONSTANT)
    Q_PROPERTY(bool changing MEMBER changing CONSTANT)
    Q_PROPERTY(bool revealing MEMBER revealing CONSTANT)
    Q_PROPERTY(bool confirming MEMBER confirming CONSTANT)
    Q_PROPERTY(QString label MEMBER label CONSTANT)
    Q_PROPERTY(QString requester MEMBER requester CONSTANT)
    Q_PROPERTY(QString requesterDetails MEMBER requesterDetails CONSTANT)
    Q_PROPERTY(QString parentContext MEMBER parentContext CONSTANT)
    Q_PROPERTY(QString operation MEMBER operation CONSTANT)
    Q_PROPERTY(QString scope MEMBER scope CONSTANT)
    Q_PROPERTY(QString application MEMBER application CONSTANT)
    Q_PROPERTY(QString headline MEMBER headline CONSTANT)
    Q_PROPERTY(QString reason MEMBER reason CONSTANT)
    Q_PROPERTY(QString reasonSource MEMBER reasonSource CONSTANT)
    Q_PROPERTY(QString agent MEMBER agent CONSTANT)
    Q_PROPERTY(QString agentContext MEMBER agentContext CONSTANT)
    Q_PROPERTY(bool adoptsLoginPassword MEMBER adoptsLoginPassword CONSTANT)
    Q_PROPERTY(bool unlocking READ unlocking CONSTANT)
    Q_PROPERTY(bool offersSignInPassword READ offersSignInPassword CONSTANT)
    Q_PROPERTY(bool requesterKnown MEMBER requesterKnown CONSTANT)
    Q_PROPERTY(bool executableKnown MEMBER executableKnown CONSTANT)
    Q_PROPERTY(bool reviewed READ reviewed NOTIFY reviewChanged)
    Q_PROPERTY(QString status MEMBER status NOTIFY statusChanged)
public:
    bool creation = false, changing = false, revealing = false, confirming = false;
    QString label;
    QString status;
    QString requester, requesterDetails, parentContext, operation, scope, application;
    // AGENT-CONTRACT (ADR-0467): headline names the operation in plain words and
    // is also the window-title suffix. reason/reasonSource/agent come from the
    // QMP3 frame and are the requester's own unverified words or daemon-observed
    // context; they are display-escaped here and QML must keep them PlainText.
    // All three are empty when the daemon had nothing to say.
    QString headline, reason, reasonSource, agent;
    // One "Who is asking" sentence describing the observed agent or SSH origin.
    QString agentContext;
    // The daemon observed a sign-in password it could not use (ADR-0467). The unlock
    // dialog then offers the optional "Your sign-in password" field; the daemon re-keys
    // the keyring to what is typed there only if it matches what the sign-in produced.
    bool adoptsLoginPassword = false;
    bool requesterKnown = false, executableKnown = false;
    // Set once before QML construction. Reject mixed/unknown action metadata.
    bool setRequest(const QString &action, const protocol::PromptMetadata &);
    bool reviewed() const { return reviewed_; }
    // True for the plain unlock family (unlock, portal-unlock, import-unlock).
    bool unlocking() const { return !creation && !changing && !revealing && !confirming; }
    // True only on an unlock the daemon flagged: the sign-in field is shown, and the answer is
    // a QKP1 frame (keyring password, typed sign-in password, possibly empty) instead of the
    // bare password. Every other prompt keeps its existing answer format.
    bool offersSignInPassword() const { return adoptsLoginPassword && unlocking(); }
    Q_INVOKABLE bool review();
    Q_INVOKABLE bool approve(QString password, QString confirmation, QString oldPassword = {},
                             QString signInPassword = {});
    Q_INVOKABLE void cancel();
Q_SIGNALS:
    void clearFields();
    void statusChanged();
    void reviewChanged();
private:
    bool reviewed_ = false;
};
}

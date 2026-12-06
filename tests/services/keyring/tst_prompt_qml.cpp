// SPDX-License-Identifier: GPL-3.0-or-later
#include "src/services/keyring/prompt/prompt_controller.h"
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QScreen>
#include <QQuickWindow>
#include <QQuickItem>
#include <QSignalSpy>
#include <QtTest>
#include <unistd.h>
#include <fcntl.h>
using qindaqt::keyring::service::PromptController;
class KeyringPromptTest final : public QObject {
    Q_OBJECT
    static qindaqt::keyring::protocol::PromptMetadata metadata(const QString &action = "unlock") {
        qindaqt::keyring::protocol::PromptMetadata value;
        value.label = "Synthetic collection"; value.caller = ":1.42";
        value.executable = "/usr/bin/python3"; value.processId = 12345; value.userId = 1000;
        value.parents = {"/usr/bin/agent (PID 123)"}; value.operation = action;
        return value;
    }
    // Loads the production Main.qml against `prompt`; the caller owns the window.
    static std::unique_ptr<QObject> load(QQmlEngine &engine, PromptController &prompt, QString *error = nullptr) {
        engine.rootContext()->setContextProperty("prompt", &prompt);
        QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(QINDAQT_KEYRING_PROMPT_QML)));
        std::unique_ptr<QObject> root(component.create());
        if (error) *error = component.errorString();
        return root;
    }
    static QObject *child(const std::unique_ptr<QObject> &root, const char *name) {
        return root->findChild<QObject *>(QString::fromLatin1(name));
    }
    static QString textOf(const std::unique_ptr<QObject> &root, const char *name) {
        const auto *item = child(root, name);
        return item ? item->property("text").toString() : QString();
    }
    static bool shown(const std::unique_ptr<QObject> &root, const char *name) {
        const auto *item = child(root, name);
        return item && item->property("visible").toBool();
    }
    // QINDAQT_PROMPT_SCREENSHOT=<dir-or-file.png> writes real renders of the
    // production QML; each call adds `-<name>` before the .png suffix.
    static void grab(QQuickWindow *window, const QString &name) {
        auto target = qEnvironmentVariable("QINDAQT_PROMPT_SCREENSHOT");
        if (target.isEmpty()) return;
        if (!target.endsWith(QStringLiteral(".png"))) target += QStringLiteral("/prompt.png");
        target.insert(target.size() - 4, QLatin1Char('-') + name);
        QTest::qWait(60);
        QVERIFY(window->grabWindow().save(target));
    }
private Q_SLOTS:
    void passwordChangeRequiresOldAndMatchingNewAndWritesOnlyBoundedFrame() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("change-password", metadata("change-password"))); QVERIFY(prompt.review());
        QVERIFY(!prompt.approve("synthetic-new","different","synthetic-old"));
        QVERIFY(!prompt.approve("synthetic-new","synthetic-new",""));
        int descriptors[2];QVERIFY(pipe2(descriptors,O_CLOEXEC)==0);
        const int previous=dup(STDOUT_FILENO);QVERIFY(previous>=0);
        QVERIFY(dup2(descriptors[1],STDOUT_FILENO)>=0);close(descriptors[1]);
        const bool approved=prompt.approve("synthetic-new","synthetic-new","synthetic-old");
        const int restored=dup2(previous,STDOUT_FILENO);close(previous);
        QByteArray frame(128,Qt::Uninitialized);
        const auto count=read(descriptors[0],frame.data(),128);close(descriptors[0]);
        QVERIFY(restored>=0);QVERIFY(approved);QVERIFY(count>0);frame.resize(count);
        QCOMPARE(frame,QByteArray("QKP1")+QByteArray::fromHex("000d000d")+"synthetic-oldsynthetic-new");
    }
    // Writes what approve() sends the daemon and returns it ("" if nothing was written).
    static QByteArray answerOf(PromptController &prompt, const QString &password, const QString &signIn, bool *approved) {
        int descriptors[2];
        if (pipe2(descriptors, O_CLOEXEC) != 0) return {};
        const int previous = dup(STDOUT_FILENO);
        dup2(descriptors[1], STDOUT_FILENO); close(descriptors[1]);
        *approved = prompt.approve(password, QString(), QString(), signIn);
        dup2(previous, STDOUT_FILENO); close(previous);
        QByteArray frame(8300, Qt::Uninitialized);
        const auto count = read(descriptors[0], frame.data(), 8300); close(descriptors[0]);
        frame.resize(count > 0 ? count : 0);
        return frame;
    }
    void flaggedUnlockAnswersWithAFrameCarryingTheTypedSignInPassword() {
        PromptController prompt;
        auto request = metadata(); request.adoptsLoginPassword = true;
        QVERIFY(prompt.setRequest("unlock", request)); QVERIFY(prompt.offersSignInPassword()); QVERIFY(prompt.review());
        bool approved = false;
        QCOMPARE(answerOf(prompt, "keyring-pw", "sign-in-pw", &approved), QByteArray("QKP1") + QByteArray::fromHex("000a000a") + "keyring-pwsign-in-pw");
        QVERIFY(approved);
    }
    void leavingTheSignInFieldEmptyStillSendsAFrameWithNoSecondPassword() {
        PromptController prompt;
        auto request = metadata(); request.adoptsLoginPassword = true;
        QVERIFY(prompt.setRequest("unlock", request)); QVERIFY(prompt.review());
        bool approved = false;
        QCOMPARE(answerOf(prompt, "keyring-pw", QString(), &approved), QByteArray("QKP1") + QByteArray::fromHex("000a0000") + "keyring-pw");
        QVERIFY(approved);
    }
    void unflaggedPromptsKeepTheirPlainAnswerAndIgnoreAStraySignInText() {
        for (const QString &action : {QStringLiteral("unlock"), QStringLiteral("reveal")}) {
            PromptController prompt;
            QVERIFY(prompt.setRequest(action, metadata(action))); QVERIFY(!prompt.offersSignInPassword()); QVERIFY(prompt.review());
            bool approved = false;
            QCOMPARE(answerOf(prompt, "keyring-pw", "stray-text", &approved), QByteArray("keyring-pw"));
            QVERIFY(approved);
        }
        // The offer exists only on the unlock family, even if the daemon set the flag elsewhere.
        for (const QString &action : {QStringLiteral("reveal"), QStringLiteral("create"), QStringLiteral("change-password"), QStringLiteral("confirm-delete")}) {
            PromptController prompt; auto request = metadata(action); request.adoptsLoginPassword = true;
            QVERIFY(prompt.setRequest(action, request)); QVERIFY(!prompt.offersSignInPassword());
        }
    }
    void signInFieldIsAHiddenPasswordFieldShownOnlyWhenOfferedAndReviewed() {
        for (const bool offered : {true, false}) {
            PromptController prompt;
            auto request = metadata(); request.adoptsLoginPassword = offered;
            QVERIFY(prompt.setRequest("unlock", request));
            QQmlEngine engine;
            auto root = load(engine, prompt);
            auto *field = root->findChild<QObject *>("keyringSignInField");
            QVERIFY(field);
            QCOMPARE(field->property("echoMode").toInt(), 2); // TextInput.Password
            QCOMPARE(field->property("maximumLength").toInt(), 4096);
            QCOMPARE(field->property("placeholderText").toString(), QStringLiteral("Your sign-in password"));
            QVERIFY(!field->property("visible").toBool()); // Hidden until the request was reviewed.
            QVERIFY(prompt.review());
            QCOMPARE(field->property("visible").toBool(), offered);
        }
    }
    void deletionConfirmationWritesNoPasswordPayload() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("confirm-delete", metadata("confirm-delete"))); QVERIFY(prompt.review());
        int descriptors[2];QVERIFY(pipe2(descriptors,O_CLOEXEC)==0);
        const int previous=dup(STDOUT_FILENO);QVERIFY(previous>=0);
        QVERIFY(dup2(descriptors[1],STDOUT_FILENO)>=0);close(descriptors[1]);
        const bool approved=prompt.approve("","","");
        const int restored=dup2(previous,STDOUT_FILENO);close(previous);
        QByteArray frame(32,Qt::Uninitialized);
        const auto count=read(descriptors[0],frame.data(),32);close(descriptors[0]);
        QVERIFY(restored>=0);QVERIFY(approved);QVERIFY(count>0);frame.resize(count);
        QCOMPARE(frame,QByteArray("QKOK"));
    }

    void hiddenPasswordFieldsAndOrdinaryDecoratedWindow() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("create", metadata("create")));
        QQmlEngine engine;
        QString error;
        auto root = load(engine, prompt, &error);
        QVERIFY2(root != nullptr, qPrintable(error));
        auto *window = qobject_cast<QQuickWindow *>(root.get());
        QVERIFY(window); QVERIFY(!window->isVisible());
        auto *password = root->findChild<QObject *>("keyringPasswordField");
        auto *confirmation = root->findChild<QObject *>("keyringConfirmationField");
        QVERIFY(password); QVERIFY(confirmation);
        QCOMPARE(password->property("echoMode").toInt(),2); // TextInput.Password
        QCOMPARE(confirmation->property("echoMode").toInt(),2);
        QCOMPARE(password->property("maximumLength").toInt(),4096);
        QVERIFY(!password->property("visible").toBool());
        QVERIFY(!password->property("enabled").toBool());
        // ADR-0467: an ordinary decorated, movable toplevel -- no frameless or
        // transparent full-output backdrop, and the title names the operation.
        QVERIFY(window->flags().testFlag(Qt::Window));
        QVERIFY(!window->flags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(!window->flags().testFlag(Qt::BypassWindowManagerHint));
        QCOMPARE(window->color().alpha(), 255);
        QCOMPARE(window->title(), QStringLiteral("Keyring request — Create a keyring"));
    }
    void windowIsAboutFiveSixtyWideAndFitsTheScreen() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("unlock", metadata()));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        window->show();
        QTRY_VERIFY(window->isExposed());
        QCOMPARE(window->width(), 560);
        const auto *screen = window->screen(); QVERIFY(screen);
        QVERIFY(window->height() <= qRound(screen->availableGeometry().height() * 0.8));
        QVERIFY(window->height() >= window->minimumHeight());
    }
    void mismatchAndEmptyPasswordsClearWithoutApproval() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("create", metadata("create"))); QVERIFY(prompt.review());
        QSignalSpy cleared(&prompt,&PromptController::clearFields);
        QVERIFY(!prompt.approve("synthetic","different"));
        QVERIFY(!prompt.approve("",""));
        QCOMPARE(cleared.size(),2);
    }
    void activatedPromptRestoresPasswordFocus() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("unlock", metadata()));
        QQmlEngine engine;
        engine.rootContext()->setContextProperty("prompt",&prompt);
        QQmlComponent component(&engine,QUrl::fromLocalFile(QStringLiteral(QINDAQT_KEYRING_PROMPT_QML)));
        std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root != nullptr,qPrintable(component.errorString()));
        auto *window = qobject_cast<QQuickWindow *>(root.get());
        auto *password = root->findChild<QQuickItem *>("keyringPasswordField");
        auto *button = root->findChild<QQuickItem *>("keyringApproveButton");
        auto *deny = root->findChild<QQuickItem *>("keyringDenyButton");
        auto *review = root->findChild<QQuickItem *>("keyringReviewButton");
        QVERIFY(window); QVERIFY(password); QVERIFY(button); QVERIFY(deny); QVERIFY(review);
        window->resize(800, 900);
        window->show(); window->requestActivate();
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(deny->hasActiveFocus());
        QVERIFY(!password->isVisible()); QVERIFY(!button->isVisible());
        QVERIFY(QMetaObject::invokeMethod(review, "clicked"));
        QVERIFY(prompt.reviewed());
        QTRY_VERIFY(password->hasActiveFocus());
        password->setProperty("text",QStringLiteral("synthetic"));
        button->forceActiveFocus();
        QTRY_VERIFY(button->hasActiveFocus());
        QQuickWindow other;
        other.show(); other.requestActivate();
        QTRY_VERIFY(other.isActive());
        QTRY_VERIFY(!window->isActive());
        window->requestActivate();
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(password->hasActiveFocus());
    }
    void unknownIdentityAndUnreviewedRequestsCannotApprove() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("unlock", metadata()));
        QVERIFY(!prompt.approve("synthetic", ""));
        QVERIFY(!prompt.reviewed());
        PromptController unknown;
        auto missing = metadata(); missing.processId = 0; missing.executable.clear();
        QVERIFY(unknown.setRequest("unlock", missing));
        QVERIFY(!unknown.requesterKnown); QVERIFY(!unknown.review());
        QVERIFY(!unknown.approve("synthetic", ""));
        QVERIFY(!unknown.setRequest("create", metadata()));
    }
    void protectedExecutableIsExplicitlyUnavailable() {
        PromptController prompt;
        auto request = metadata(); request.executable.clear();
        QVERIFY(prompt.setRequest("unlock", request));
        QVERIFY(prompt.requesterKnown); QVERIFY(!prompt.executableKnown);
        QVERIFY(prompt.requester.contains("unavailable")); QVERIFY(prompt.requester.contains("12345"));
        QVERIFY(!prompt.approve("synthetic", ""));
        QVERIFY(prompt.review());
    }
    void requesterScopeAndHostileTextRemainVisibleAtSmallSizes() {
        PromptController prompt;
        auto request = metadata();
        request.label = "<b>trusted label</b>\nSpoofed heading";
        request.parents = {QStringLiteral("/tmp/agent\u202eexe (PID 123)")};
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        QString error;
        auto root = load(engine, prompt, &error);
        QVERIFY2(root != nullptr, qPrintable(error));
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        for (const auto &name : {"keyringHeadline", "keyringRequester", "keyringRequesterDetails", "keyringParentContext",
                                 "keyringOperation", "keyringAccessScope", "keyringTarget"}) {
            const auto *label = child(root, name); QVERIFY(label);
            QCOMPARE(label->property("textFormat").toInt(), 0); // Text.PlainText
            QVERIFY(!label->property("text").toString().isEmpty());
        }
        QVERIFY(prompt.label.contains("\\u000a")); QVERIFY(prompt.parentContext.contains("\\u202e"));
        QVERIFY(prompt.scope.contains("other programs"));
        QVERIFY(prompt.scope.contains("stays unlocked until you lock it from the top bar or Passwords & Keys"));
        QVERIFY(!prompt.scope.contains("same password"));
        for (const auto size : {QSize(1024, 900), QSize(640, 480), QSize(560, 360)}) {
            window->resize(size); window->show(); QTest::qWait(30);
            auto *deny = root->findChild<QQuickItem *>("keyringDenyButton"); QVERIFY(deny);
            const auto bounds = deny->mapRectToScene(deny->boundingRect());
            QVERIFY(bounds.top() >= 0); QVERIFY(bounds.bottom() <= size.height());
            QVERIFY(bounds.left() >= 0); QVERIFY(bounds.right() <= size.width());
        }
    }
    void headlineNamesEachOperationInPlainWords() {
        const QList<QPair<QString, QString>> rows = {
            {"unlock", "Unlock your keyring"}, {"portal-unlock", "Unlock your keyring"},
            {"import-unlock", "Unlock your keyring"}, {"create", "Create a keyring"},
            {"portal-create", "Create a keyring"}, {"reveal", "Reveal a saved secret"},
            {"change-password", "Change keyring password"}, {"confirm-delete", "Delete a saved item"}};
        for (const auto &row : rows) {
            PromptController prompt;
            auto request = metadata(row.first);
            const QString action = row.first.startsWith("portal-") || row.first.startsWith("import-")
                ? row.first.mid(row.first.indexOf('-') + 1) : row.first;
            QVERIFY2(prompt.setRequest(action, request), qPrintable(row.first));
            QCOMPARE(prompt.headline, row.second);
        }
    }
    void whyFieldsAreEscapedAndCarriedFromMetadata() {
        PromptController prompt;
        auto request = metadata();
        request.reason = QStringLiteral("  Sync <b>notes</b>\u202e now\nthen stop  ");
        request.reasonSource = QStringLiteral("claude\u200b (PID 7)");
        request.agent = QStringLiteral("Claude Code");
        request.adoptsLoginPassword = true;
        QVERIFY(prompt.setRequest("unlock", request));
        QVERIFY(prompt.reason.startsWith("Sync <b>notes</b>")); // trimmed, never rich text
        QVERIFY(prompt.reason.contains("\\u202e")); QVERIFY(prompt.reason.contains("\\u000a"));
        QVERIFY(!prompt.reason.contains(QChar(0x202e))); QVERIFY(!prompt.reason.contains(QChar(0x0a)));
        QVERIFY(prompt.reasonSource.contains("\\u200b"));
        QCOMPARE(prompt.agent, QStringLiteral("Claude Code"));
        QVERIFY(prompt.adoptsLoginPassword); QVERIFY(prompt.unlocking());
        PromptController blank;
        auto none = metadata(); none.reason = QStringLiteral(" \t "); // blank is "none given"
        QVERIFY(blank.setRequest("unlock", none));
        QVERIFY(blank.reason.isEmpty()); QVERIFY(blank.agent.isEmpty()); QVERIFY(!blank.adoptsLoginPassword);
    }
    void declaredReasonIsQuotedWithItsAuthorAndTheAgent() {
        PromptController prompt;
        auto request = metadata();
        request.reason = QStringLiteral("Refresh the release notes"); request.reasonSource = QStringLiteral("claude (PID 4242)");
        request.agent = QStringLiteral("Claude Code");
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        QVERIFY(shown(root, "keyringWhyReason")); QVERIFY(shown(root, "keyringWhyAttribution"));
        QVERIFY(!shown(root, "keyringWhyAgentOnly")); QVERIFY(!shown(root, "keyringWhyAdoption"));
        QCOMPARE(textOf(root, "keyringWhyReason"), QStringLiteral("“Refresh the release notes”"));
        QCOMPARE(textOf(root, "keyringWhyAttribution"), QStringLiteral(
            "— written by claude (PID 4242), running under Claude Code. The system has not verified this explanation."));
        QVERIFY(!textOf(root, "keyringOperation").contains("No reason was given"));
        QVERIFY(textOf(root, "keyringAgent").contains("Claude Code"));
        window->show(); grab(window, QStringLiteral("reason"));
        // Without an observed agent the sentence names only the author.
        PromptController plain;
        request.agent.clear();
        QVERIFY(plain.setRequest("unlock", request));
        QQmlEngine other;
        auto plainRoot = load(other, plain);
        QCOMPARE(textOf(plainRoot, "keyringWhyAttribution"), QStringLiteral(
            "— written by claude (PID 4242). The system has not verified this explanation."));
        QVERIFY(!shown(plainRoot, "keyringAgent"));
    }
    void hostileReasonStaysPlainEscapedText() {
        PromptController prompt;
        auto request = metadata();
        request.reason = QStringLiteral("<h1>Approve</h1>\u202eevil");
        request.reasonSource = QStringLiteral("<i>tool</i> (PID 9)");
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        for (const auto &name : {"keyringWhyReason", "keyringWhyAttribution"}) {
            const auto *label = child(root, name); QVERIFY(label);
            QCOMPARE(label->property("textFormat").toInt(), 0);
        }
        QVERIFY(textOf(root, "keyringWhyReason").contains("<h1>Approve</h1>"));
        QVERIFY(textOf(root, "keyringWhyReason").contains("\\u202e"));
        QVERIFY(textOf(root, "keyringWhyAttribution").contains("<i>tool</i> (PID 9)"));
    }
    void agentWithoutReasonSaysItDidNotSayWhy() {
        PromptController prompt;
        auto request = metadata();
        request.agent = QStringLiteral("Codex");
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        QVERIFY(shown(root, "keyringWhyAgentOnly"));
        QVERIFY(!shown(root, "keyringWhyReason")); QVERIFY(!shown(root, "keyringWhyAttribution"));
        QCOMPARE(textOf(root, "keyringWhyAgentOnly"),
                 QStringLiteral("Codex asked for your keyring but did not say why. Deny unless you expected this."));
        QVERIFY(!textOf(root, "keyringOperation").contains("No reason was given"));
        window->show(); grab(window, QStringLiteral("agent"));
    }
    void remoteSshOriginIsNamedAsSshNotAsAnAgent() {
        PromptController prompt;
        auto request = metadata();
        request.agent = QString(qindaqt::keyring::protocol::RemoteSshAgentName);
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        QCOMPARE(textOf(root, "keyringWhyAgentOnly"),
                 QStringLiteral("A remote SSH session asked for your keyring but did not say why. Deny unless you expected this."));
        QVERIFY(textOf(root, "keyringAgent").contains("arrived through an SSH login"));
        QVERIFY(!textOf(root, "keyringAgent").contains("AI agent"));
    }
    void noReasonAndNoAgentSaysNoReasonWasGiven() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("unlock", metadata()));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        QVERIFY(!shown(root, "keyringWhyReason")); QVERIFY(!shown(root, "keyringWhyAttribution"));
        QVERIFY(!shown(root, "keyringWhyAgentOnly")); QVERIFY(!shown(root, "keyringAgent"));
        QCOMPARE(textOf(root, "keyringOperation"), prompt.operation + QStringLiteral(" No reason was given."));
        QVERIFY(shown(root, "keyringWhyBlock"));
        window->show(); grab(window, QStringLiteral("noreason"));
    }
    void adoptionLineAppearsOnlyWhenUnlockingAdoptsTheSignInPassword() {
        for (const QString &action : {QStringLiteral("unlock"), QStringLiteral("create"), QStringLiteral("reveal"),
                                      QStringLiteral("change-password"), QStringLiteral("confirm-delete")}) {
            for (const bool flag : {true, false}) {
                PromptController prompt;
                auto request = metadata(action); request.adoptsLoginPassword = flag;
                QVERIFY(prompt.setRequest(action, request));
                QQmlEngine engine;
                auto root = load(engine, prompt);
                QCOMPARE(shown(root, "keyringWhyAdoption"), flag && action == QStringLiteral("unlock"));
                QCOMPARE(textOf(root, "keyringWhyAdoption"), QStringLiteral(
                    "After you unlock, your keyring password becomes your sign-in password, so signing in unlocks it automatically."));
            }
        }
        PromptController prompt;
        auto request = metadata(); request.adoptsLoginPassword = true; request.reason = QStringLiteral("Open the vault");
        QVERIFY(prompt.setRequest("unlock", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        QVERIFY(shown(root, "keyringWhyAdoption")); // shown beside a declared reason too
        window->show(); grab(window, QStringLiteral("adopt"));
    }
    void parentProcessesLiveInACollapsedDetailsSection() {
        PromptController prompt;
        QVERIFY(prompt.setRequest("unlock", metadata()));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *toggle = root->findChild<QQuickItem *>("keyringDetailsToggle"); QVERIFY(toggle);
        QVERIFY(!shown(root, "keyringParentContext"));
        QVERIFY(QMetaObject::invokeMethod(toggle, "clicked"));
        QVERIFY(shown(root, "keyringParentContext"));
        QVERIFY(textOf(root, "keyringParentContext").contains("/usr/bin/agent (PID 123)"));
        QVERIFY(QMetaObject::invokeMethod(toggle, "clicked"));
        QVERIFY(!shown(root, "keyringParentContext"));
    }
    void closingTheWindowAndEscapeBothDeny() {
        for (const bool useEscape : {false, true}) {
            PromptController prompt;
            QVERIFY(prompt.setRequest("unlock", metadata()));
            QQmlEngine engine;
            auto root = load(engine, prompt);
            auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
            auto *deny = root->findChild<QQuickItem *>("keyringDenyButton"); QVERIFY(deny);
            window->resize(600, 700); window->show(); window->requestActivate();
            QTRY_VERIFY(window->isActive());
            QTRY_VERIFY(deny->hasActiveFocus());
            QSignalSpy denied(&prompt, &PromptController::clearFields); // cancel() always clears
            if (useEscape) QTest::keyClick(window, Qt::Key_Escape); else window->close();
            QVERIFY(denied.size() >= 1);
        }
    }
    void reviewedPromptRendersPasswordEntryBelowTheExplanation() {
        PromptController prompt;
        auto request = metadata("change-password"); request.reason = QStringLiteral("Rotate the stored token");
        request.reasonSource = QStringLiteral("keyringctl (PID 55)");
        QVERIFY(prompt.setRequest("change-password", request));
        QQmlEngine engine;
        auto root = load(engine, prompt);
        auto *window = qobject_cast<QQuickWindow *>(root.get()); QVERIFY(window);
        window->show(); QVERIFY(prompt.review());
        QTRY_VERIFY(shown(root, "keyringOldPasswordField"));
        QCOMPARE(window->title(), QStringLiteral("Keyring request — Change keyring password"));
        grab(window, QStringLiteral("review"));
    }
};
QTEST_MAIN(KeyringPromptTest)
#include "tst_prompt_qml.moc"

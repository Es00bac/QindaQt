// SPDX-License-Identifier: GPL-3.0-or-later
#include "polkit_request_queue.h"

#include <QPointer>
#include <QSet>
#include <QtTest>

using namespace QindaQt::Apps::PolkitAgent;

namespace {

class FakeAttempt final : public AuthenticationAttempt {
public:
    int cancelCount = 0;
    void respond(const QString &) override { }
    void cancel() override { ++cancelCount; }
};

// Behaves like polkit-qt's Session::Private::completed(): emits completed()
// and then keeps using itself. finish() reports whether the listener chain
// destroyed it inside that emission (the 2026-10-31 crash).
class SelfTouchingAttempt final : public AuthenticationAttempt {
public:
    void respond(const QString &) override { }
    void cancel() override { }
    // Returns false when this object was destroyed during the emission.
    static bool finish(SelfTouchingAttempt *attempt, bool gained)
    {
        QPointer<SelfTouchingAttempt> self(attempt);
        Q_EMIT attempt->completed(gained);
        return !self.isNull();
    }
};

AuthenticationRequest makeRequest(const QString &cookie)
{
    AuthenticationRequest request;
    request.cookie = cookie;
    request.message = QStringLiteral("Authenticate for %1").arg(cookie);
    request.identities = {
        {QStringLiteral("Jarrod C (jarrod)"), QStringLiteral("unix-user:1000"), true},
    };
    return request;
}

} // namespace

class PolkitRequestQueueTest final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void secondRequestQueuesWhileFirstIsActive();
    void cancelActivePromotesTheQueuedRequest();
    void completedRequestOutlivesItsOwnCompletedSignal();
    void polkitCancelWithDeadQueuedRequestKeepsTheActiveDialog();
    void deadQueuedRequestIsDroppedAtActivationWithoutPrompt();
    void polkitCancelOfOnlyRequestStillCancelsIt();
    void polkitCancelWithDeadActiveRequestCancelsIt();
    void polkitCancelIsNoOpWhenSeveralAreAliveAndAmbiguous();
};

namespace {
// Fake request validator: cookies in `dead` have lost their caller.
struct Harness {
    QSet<QString> dead;
    QList<FakeAttempt *> created;
    QStringList dropped;
    std::unique_ptr<PolkitRequestQueue> queue;
    Harness()
    {
        queue = std::make_unique<PolkitRequestQueue>([this](const AuthenticationRequest &request) {
            return std::make_unique<PolkitAttemptController>(
                request.identities, 0, [this](const QString &) {
                    auto attempt = std::make_unique<FakeAttempt>();
                    created.append(attempt.get());
                    return attempt;
                });
        });
        queue->setRequestValidator(
            [this](const AuthenticationRequest &r) { return !dead.contains(r.cookie); });
        QObject::connect(queue.get(), &PolkitRequestQueue::requestDropped, queue.get(),
                         [this](const AuthenticationRequest &r) { dropped.append(r.cookie); });
    }
};
} // namespace

void PolkitRequestQueueTest::polkitCancelWithDeadQueuedRequestKeepsTheActiveDialog()
{
    Harness h;
    h.queue->enqueue(makeRequest(QStringLiteral("a")));
    h.queue->enqueue(makeRequest(QStringLiteral("b")));
    h.dead.insert(QStringLiteral("b")); // caller of B pressed Ctrl-C
    h.queue->handlePolkitCancel();
    QCOMPARE(h.created.constFirst()->cancelCount, 0); // A's dialog untouched
    QCOMPARE(h.queue->activeRequest()->cookie, QStringLiteral("a"));
    QCOMPARE(h.queue->pendingCount(), 0);
    QCOMPARE(h.dropped, QStringList{QStringLiteral("b")});
}

void PolkitRequestQueueTest::deadQueuedRequestIsDroppedAtActivationWithoutPrompt()
{
    Harness h;
    QSignalSpy activated(h.queue.get(), &PolkitRequestQueue::requestActivated);
    QSignalSpy idle(h.queue.get(), &PolkitRequestQueue::queueIdle);
    h.queue->enqueue(makeRequest(QStringLiteral("a")));
    h.queue->enqueue(makeRequest(QStringLiteral("b")));
    h.queue->enqueue(makeRequest(QStringLiteral("c")));
    h.dead.insert(QStringLiteral("b"));
    h.created.constFirst()->completed(true);
    QCOMPARE(h.queue->activeRequest()->cookie, QStringLiteral("c"));
    QCOMPARE(activated.count(), 2); // a, c -- never b
    QCOMPARE(h.dropped, QStringList{QStringLiteral("b")});
    QCOMPARE(h.created.size(), 2);
    // A dead last request leaves the queue idle with nothing activated.
    h.dead.insert(QStringLiteral("d"));
    h.queue->enqueue(makeRequest(QStringLiteral("d")));
    h.created.at(1)->completed(true);
    QCOMPARE(idle.count(), 1);
    QVERIFY(!h.queue->hasActive());
    QCOMPARE(h.dropped, (QStringList{QStringLiteral("b"), QStringLiteral("d")}));
}

void PolkitRequestQueueTest::polkitCancelOfOnlyRequestStillCancelsIt()
{
    Harness h;
    h.queue->enqueue(makeRequest(QStringLiteral("a")));
    h.queue->handlePolkitCancel();
    QCOMPARE(h.created.constFirst()->cancelCount, 1);
}

void PolkitRequestQueueTest::polkitCancelWithDeadActiveRequestCancelsIt()
{
    Harness h;
    h.queue->enqueue(makeRequest(QStringLiteral("a")));
    h.queue->enqueue(makeRequest(QStringLiteral("b")));
    h.dead.insert(QStringLiteral("a"));
    h.queue->handlePolkitCancel();
    QCOMPARE(h.created.constFirst()->cancelCount, 1);
    QCOMPARE(h.queue->pendingCount(), 1); // B survives
}

void PolkitRequestQueueTest::polkitCancelIsNoOpWhenSeveralAreAliveAndAmbiguous()
{
    Harness h;
    h.queue->enqueue(makeRequest(QStringLiteral("a")));
    h.queue->enqueue(makeRequest(QStringLiteral("b")));
    h.queue->handlePolkitCancel();
    QCOMPARE(h.created.constFirst()->cancelCount, 0);
    QCOMPARE(h.queue->pendingCount(), 1);
    QVERIFY(h.dropped.isEmpty());
}

void PolkitRequestQueueTest::secondRequestQueuesWhileFirstIsActive()
{
    QList<FakeAttempt *> created;
    PolkitRequestQueue queue([&created](const AuthenticationRequest &request) {
        return std::make_unique<PolkitAttemptController>(
            request.identities, 0, [&created](const QString &) {
                auto attempt = std::make_unique<FakeAttempt>();
                created.append(attempt.get());
                return attempt;
            });
    });
    QSignalSpy activatedSpy(&queue, &PolkitRequestQueue::requestActivated);
    QSignalSpy idleSpy(&queue, &PolkitRequestQueue::queueIdle);

    queue.enqueue(makeRequest(QStringLiteral("cookie-a")));
    QCOMPARE(activatedSpy.count(), 1);
    QVERIFY(queue.activeRequest() != nullptr);
    QCOMPARE(queue.activeRequest()->cookie, QStringLiteral("cookie-a"));
    QCOMPARE(queue.pendingCount(), 0);
    QCOMPARE(created.size(), 1);

    queue.enqueue(makeRequest(QStringLiteral("cookie-b")));
    // Queued, not dropped and not activated yet: the open dialog is untouched.
    QCOMPARE(activatedSpy.count(), 1);
    QCOMPARE(queue.pendingCount(), 1);
    QCOMPARE(queue.activeRequest()->cookie, QStringLiteral("cookie-a"));
    QCOMPARE(created.size(), 1);

    created.constFirst()->completed(true);
    QCOMPARE(activatedSpy.count(), 2);
    QVERIFY(queue.activeRequest() != nullptr);
    QCOMPARE(queue.activeRequest()->cookie, QStringLiteral("cookie-b"));
    QCOMPARE(queue.pendingCount(), 0);
    QCOMPARE(created.size(), 2);
    QCOMPARE(idleSpy.count(), 0);

    created.at(1)->completed(true);
    QCOMPARE(idleSpy.count(), 1);
    QVERIFY(!queue.hasActive());
}

void PolkitRequestQueueTest::cancelActivePromotesTheQueuedRequest()
{
    QList<FakeAttempt *> created;
    PolkitRequestQueue queue([&created](const AuthenticationRequest &request) {
        return std::make_unique<PolkitAttemptController>(
            request.identities, 0, [&created](const QString &) {
                auto attempt = std::make_unique<FakeAttempt>();
                created.append(attempt.get());
                return attempt;
            });
    });
    queue.enqueue(makeRequest(QStringLiteral("cookie-a")));
    queue.enqueue(makeRequest(QStringLiteral("cookie-b")));
    queue.cancelActive();
    QCOMPARE(created.constFirst()->cancelCount, 1);
    created.constFirst()->completed(false);
    QVERIFY(queue.activeRequest() != nullptr);
    QCOMPARE(queue.activeRequest()->cookie, QStringLiteral("cookie-b"));
}

void PolkitRequestQueueTest::completedRequestOutlivesItsOwnCompletedSignal()
{
    QList<QPointer<SelfTouchingAttempt>> created;
    QPointer<PolkitAttemptController> controller;
    PolkitRequestQueue queue([&created, &controller](const AuthenticationRequest &request) {
        auto made = std::make_unique<PolkitAttemptController>(
            request.identities, 0, [&created](const QString &) {
                auto attempt = std::make_unique<SelfTouchingAttempt>();
                created.append(attempt.get());
                return attempt;
            });
        controller = made.get();
        return made;
    });
    QSignalSpy idleSpy(&queue, &PolkitRequestQueue::queueIdle);
    queue.enqueue(makeRequest(QStringLiteral("cookie-a")));

    // The right password: the queue retires the controller and its attempt,
    // but not while the attempt is still inside completed().
    QVERIFY(SelfTouchingAttempt::finish(created.constFirst(), true));
    QCOMPARE(idleSpy.count(), 1);
    QVERIFY(!queue.hasActive());
    QVERIFY(!controller.isNull());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(controller.isNull());
    QVERIFY(created.constFirst().isNull());
}

QTEST_MAIN(PolkitRequestQueueTest)
#include "tst_polkit_request_queue.moc"

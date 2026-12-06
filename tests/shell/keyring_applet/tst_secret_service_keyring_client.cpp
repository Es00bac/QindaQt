// SPDX-License-Identifier: GPL-3.0-or-later
#include "fake_secret_service.h"
#include "secret_service_keyring_client.h"

#include <QElapsedTimer>
#include <QtTest>

#include <memory>
#include <vector>

using namespace QindaQt::Shell::KeyringApplet;
using namespace QindaQt::Shell::KeyringApplet::TestSupport;
using Action = KeyringClient::Action;
using Outcome = KeyringClient::Outcome;

namespace {

struct Finished final {
    Action action;
    Outcome outcome;
};

// A client over a private bus, with its status connection and every Unlock
// connection taken from that bus. Fast timeouts keep the failure cases quick.
struct Rig final {
    PrivateBus &bus;
    QDBusConnection statusBus;
    std::unique_ptr<SecretServiceKeyringClient> client;
    std::vector<Finished> finished;
    QStringList unlockConnectionNames;

    explicit Rig(PrivateBus &privateBus, const OperationTimeouts timeouts = {2000, 3000})
        : bus(privateBus), statusBus(privateBus.connect(QStringLiteral("status")))
    {
        SecretServiceKeyringClient::Options options{
            statusBus,
            [this](const QString &name) {
                unlockConnectionNames.append(name);
                return QDBusConnection::connectToBus(bus.address, name);
            },
            timeouts};
        client = std::make_unique<SecretServiceKeyringClient>(std::move(options));
        QObject::connect(client.get(), &KeyringClient::actionFinished, client.get(),
                         [this](const Action a, const Outcome o) { finished.push_back({a, o}); });
    }

    bool settled(const KeyringStatus &expected) const { return client->status() == expected; }
};

KeyringStatus status(const bool available, const bool known, const bool hasDefault, const bool locked)
{
    KeyringStatus s;
    s.serviceAvailable = available;
    s.known = known;
    s.hasDefault = hasDefault;
    s.locked = locked;
    return s;
}

} // namespace

class SecretServiceKeyringClientTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void observingAnAbsentServiceNeverActivatesIt();
    void readsTheDefaultCollectionsLockedState();
    void followsLockStateChangesAndIgnoresItemChurn();
    void followsCollectionCreatedAndDeletedSignals();
    void followsOwnerChangesOfTheServiceName();
    void lockAllLocksEveryCollectionOnTheStatusConnection();
    void unlockDeclaresTheReasonThenUnlocksOnAConnectionOfItsOwn();
    void theUnlockConnectionIsClosedAfterEveryOutcome();
    void unlockStillWorksWhenDeclareReasonIsNotImplemented();
    void unlockWithAPromptWaitsForCompletedWithoutBlocking();
    void aDismissedPromptIsDismissedNotFailed();
    void aPromptThatNeverCompletesTimesOutAndIsDismissed();
    void unlockWithoutADefaultCollectionFails();
    void aSecondRequestWhilePendingIsRefused();

private:
    PrivateBus m_bus;
};

void SecretServiceKeyringClientTests::initTestCase()
{
    if (!m_bus.start()) {
        QSKIP("could not start a private dbus-daemon");
    }
}

void SecretServiceKeyringClientTests::observingAnAbsentServiceNeverActivatesIt()
{
    QVERIFY(!m_bus.activationMarkerExists());
    Rig rig(m_bus);
    rig.client->start();
    QTest::qWait(300);
    QVERIFY(rig.settled(status(false, false, false, false)));

    // Every action against an absent service fails without starting it.
    rig.client->refresh();
    rig.client->lockAll();
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().outcome, Outcome::Failed);
    rig.client->unlockDefault(QStringLiteral("test"));
    QTRY_COMPARE(rig.finished.size(), size_t(2));
    QCOMPARE(rig.finished.back().outcome, Outcome::Failed);
    QTest::qWait(300);
    QVERIFY2(!m_bus.activationMarkerExists(), "status or an action activated the keyring service");

    // Positive control: a plain call with the default flags does activate.
    QDBusMessage plain = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.secrets"), QStringLiteral("/org/freedesktop/secrets"),
        QStringLiteral("org.freedesktop.Secret.Service"), QStringLiteral("ReadAlias"));
    plain.setArguments({QStringLiteral("default")});
    rig.statusBus.asyncCall(plain, 2000);
    QTRY_VERIFY2(m_bus.activationMarkerExists(), "the activation file does not work, so this test proves nothing");
}

void SecretServiceKeyringClientTests::readsTheDefaultCollectionsLockedState()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    QVERIFY(service.publish());

    {
        Rig rig(m_bus);
        QSignalSpy changed(rig.client.get(), &KeyringClient::statusChanged);
        service.locked = true;
        rig.client->start();
        QTRY_VERIFY(rig.settled(status(true, true, true, true)));
        QVERIFY(changed.count() >= 1);
    }
    {
        Rig rig(m_bus);
        service.locked = false;
        rig.client->start();
        QTRY_VERIFY(rig.settled(status(true, true, true, false)));
    }
    service.withdraw();
}

void SecretServiceKeyringClientTests::followsLockStateChangesAndIgnoresItemChurn()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));

    service.setLocked(true);
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));
    service.setLocked(false);
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));

    // Item-level PropertiesChanged must not trigger a re-read.
    QTest::qWait(150);
    const int readsBefore = service.count(QStringLiteral("GetLocked"));
    for (int i = 0; i < 20; ++i) {
        service.emitItemPropertiesChanged();
    }
    QTest::qWait(300);
    QCOMPARE(service.count(QStringLiteral("GetLocked")), readsBefore);

    // A burst of collection changes collapses into a bounded number of reads.
    const int burstBefore = service.count(QStringLiteral("GetLocked"));
    for (int i = 0; i < 25; ++i) {
        service.emitServiceSignal(QStringLiteral("CollectionChanged"));
    }
    QTest::qWait(400);
    const int burstReads = service.count(QStringLiteral("GetLocked")) - burstBefore;
    QVERIFY2(burstReads >= 1 && burstReads <= 3, qPrintable(QString::number(burstReads)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::followsCollectionCreatedAndDeletedSignals()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));

    service.hasDefault = false;
    service.emitServiceSignal(QStringLiteral("CollectionDeleted"));
    QTRY_VERIFY(rig.settled(status(true, true, false, false)));

    service.hasDefault = true;
    service.locked = true;
    service.emitServiceSignal(QStringLiteral("CollectionCreated"));
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::followsOwnerChangesOfTheServiceName()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));

    service.withdraw();
    // A vanished service must not leave a stale "unlocked" padlock behind.
    QTRY_VERIFY(rig.settled(status(false, false, false, false)));

    service.locked = true;
    QVERIFY(service.publish());
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::lockAllLocksEveryCollectionOnTheStatusConnection()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));

    rig.client->lockAll();
    QCOMPARE(rig.finished.size(), size_t(0)); // asynchronous: returned before any reply
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().action, Action::Lock);
    QCOMPARE(rig.finished.back().outcome, Outcome::Succeeded);
    QCOMPARE(service.count(QStringLiteral("Lock")), 1);
    QVERIFY(service.log.filter(QStringLiteral("Lock|")).constFirst().endsWith(
        FakeSecretService::Default + QLatin1Char(',') + FakeSecretService::Other));
    QCOMPARE(service.sender(QStringLiteral("Lock")), rig.statusBus.baseService());
    QVERIFY(rig.unlockConnectionNames.isEmpty()); // Lock declares nothing
    QCOMPARE(service.count(QStringLiteral("DeclareReason")), 0);
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::unlockDeclaresTheReasonThenUnlocksOnAConnectionOfItsOwn()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));
    service.log.clear();

    const QString reason = QStringLiteral("You chose Unlock in the top bar.");
    rig.client->unlockDefault(reason);
    QCOMPARE(rig.finished.size(), size_t(0));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().action, Action::Unlock);
    QCOMPARE(rig.finished.back().outcome, Outcome::Succeeded);

    // The order the daemon relies on: reason first, then the unlock. Only the
    // unlock connection's own calls count; the status connection may re-read
    // the state at any time once the collection flips.
    const QString declarer = service.sender(QStringLiteral("DeclareReason"));
    QVERIFY(!declarer.isEmpty());
    QStringList calls;
    for (const QString &line : service.log) {
        const QString kind = line.section(QLatin1Char('|'), 0, 0);
        if (line.section(QLatin1Char('|'), 1, 1) == declarer
            && (kind == QLatin1String("DeclareReason") || kind == QLatin1String("Unlock")
                || kind == QLatin1String("ReadAlias"))) {
            calls.append(kind);
        }
    }
    QCOMPARE(calls, (QStringList{QStringLiteral("DeclareReason"), QStringLiteral("ReadAlias"),
                                 QStringLiteral("Unlock")}));
    QVERIFY(service.log.filter(QStringLiteral("DeclareReason|")).constFirst().endsWith(
        QLatin1Char('|') + reason));
    QVERIFY(service.log.filter(QStringLiteral("Unlock|")).constFirst().endsWith(
        QLatin1Char('|') + FakeSecretService::Default));

    // Same connection for both, and not the shell's long-lived one, so the
    // declaration cannot outlive this request on the status connection.
    QCOMPARE(service.sender(QStringLiteral("Unlock")), declarer);
    QVERIFY(declarer != rig.statusBus.baseService());
    QCOMPARE(rig.unlockConnectionNames.size(), 1);
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::theUnlockConnectionIsClosedAfterEveryOutcome()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    const QString declarer = service.sender(QStringLiteral("DeclareReason"));
    QVERIFY(!declarer.isEmpty());
    // Disconnecting is what removes a declared reason in the daemon.
    auto probe = m_bus.connect(QStringLiteral("probe"));
    QTRY_VERIFY2(!probe.interface()->isServiceRegistered(declarer).value(),
                 "the unlock connection is still open");
    service.withdraw();
}

void SecretServiceKeyringClientTests::unlockStillWorksWhenDeclareReasonIsNotImplemented()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    service.declareReasonSupported = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().outcome, Outcome::Succeeded);
    QCOMPARE(service.count(QStringLiteral("DeclareReason")), 1);
    QCOMPARE(service.count(QStringLiteral("Unlock")), 1);
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::unlockWithAPromptWaitsForCompletedWithoutBlocking()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    service.unlockNeedsPrompt = true;
    service.promptDelayMs = 400;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    // The fake shares this thread's event loop: any blocking call from the
    // client would stall it for the whole call timeout. Count timer ticks
    // while the prompt is pending to prove the loop kept running.
    int ticks = 0;
    QTimer ticker;
    ticker.setInterval(20);
    QObject::connect(&ticker, &QTimer::timeout, &ticker, [&ticks] { ++ticks; });
    ticker.start();
    QElapsedTimer elapsed;
    elapsed.start();

    rig.client->unlockDefault(QStringLiteral("reason"));
    QVERIFY(elapsed.elapsed() < 100); // the call itself returned at once
    QTRY_VERIFY(service.count(QStringLiteral("Prompt|")) == 1);
    QCOMPARE(rig.finished.size(), size_t(0)); // still waiting for the owner
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QVERIFY(ticks >= 10);
    QCOMPARE(rig.finished.back().outcome, Outcome::Succeeded);
    // Prompt("") with no parent window.
    QVERIFY(service.log.filter(QStringLiteral("Prompt|")).constFirst().endsWith(QLatin1Char('|')));
    QTRY_VERIFY(rig.settled(status(true, true, true, false)));
    service.withdraw();
}

void SecretServiceKeyringClientTests::aDismissedPromptIsDismissedNotFailed()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    service.unlockNeedsPrompt = true;
    service.promptDismisses = true;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().outcome, Outcome::Dismissed);
    QVERIFY(rig.settled(status(true, true, true, true))); // still locked
    service.withdraw();
}

void SecretServiceKeyringClientTests::aPromptThatNeverCompletesTimesOutAndIsDismissed()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    service.unlockNeedsPrompt = true;
    service.promptNeverCompletes = true;
    QVERIFY(service.publish());
    Rig rig(m_bus, OperationTimeouts{2000, 250});
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().outcome, Outcome::TimedOut);
    QTRY_COMPARE(service.count(QStringLiteral("Dismiss")), 1);
    service.withdraw();
}

void SecretServiceKeyringClientTests::unlockWithoutADefaultCollectionFails()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.hasDefault = false;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, false, false)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    QTRY_COMPARE(rig.finished.size(), size_t(1));
    QCOMPARE(rig.finished.back().outcome, Outcome::Failed);
    QCOMPARE(service.count(QStringLiteral("Unlock")), 0);
    service.withdraw();
}

void SecretServiceKeyringClientTests::aSecondRequestWhilePendingIsRefused()
{
    auto serviceBus = m_bus.connect(QStringLiteral("service"));
    FakeSecretService service(serviceBus);
    service.locked = true;
    service.unlockNeedsPrompt = true;
    service.promptDelayMs = 400;
    QVERIFY(service.publish());
    Rig rig(m_bus);
    rig.client->start();
    QTRY_VERIFY(rig.settled(status(true, true, true, true)));

    rig.client->unlockDefault(QStringLiteral("reason"));
    rig.client->lockAll();
    QTRY_VERIFY(rig.finished.size() >= 1);
    QCOMPARE(rig.finished.front().action, Action::Lock);
    QCOMPARE(rig.finished.front().outcome, Outcome::Failed);
    QTRY_COMPARE(rig.finished.size(), size_t(2));
    QCOMPARE(rig.finished.back().action, Action::Unlock);
    QCOMPARE(rig.finished.back().outcome, Outcome::Succeeded);
    QCOMPARE(service.count(QStringLiteral("Lock|")), 0);
    service.withdraw();
}

QTEST_GUILESS_MAIN(SecretServiceKeyringClientTests)
#include "tst_secret_service_keyring_client.moc"

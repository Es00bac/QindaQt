// SPDX-License-Identifier: GPL-3.0-or-later
#include "requester_identity.h"
#include <QDBusConnectionInterface>
#include <QtTest>
#include <unistd.h>
using namespace qindaqt::keyring::service;
class RequesterIdentityTest final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void busCredentialsIdentifyActualProcess() {
        const auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.isConnected());
        const auto identity = identifyRequester(bus, bus.baseService());
        QCOMPARE(identity.pid, static_cast<quint32>(getpid()));
        QCOMPARE(identity.uid, static_cast<quint32>(geteuid()));
        QVERIFY(identity.started > 0); QVERIFY(identity.executable.startsWith('/'));
        QVERIFY(identity.parents.size() <= 6);
        QVERIFY(requesterUnchanged(bus, bus.baseService(), identity));
        auto changed = identity; ++changed.started;
        QVERIFY(!requesterUnchanged(bus, bus.baseService(), changed));
        changed = identity; changed.executable = "/spoofed/agent";
        QVERIFY(!requesterUnchanged(bus, bus.baseService(), changed));
        QVERIFY(identifyRequester(bus, "org.freedesktop.DBus").executable.isEmpty());
    }
    void lineageStartsAtTheRequesterAndStaysBounded() {
        const auto bus = QDBusConnection::sessionBus();
        const auto identity = identifyRequester(bus, bus.baseService());
        QVERIFY(!identity.lineage.isEmpty());
        QCOMPARE(identity.lineage.first().pid, static_cast<quint32>(getpid()));
        QCOMPARE(identity.lineage.first().started, identity.started);
        QCOMPARE(identity.lineage.first().executable, identity.executable);
        QVERIFY(identity.lineage.size() <= 1 + MaxLineageAncestors);
        QSet<quint32> seen;
        for (const auto &process : identity.lineage) {
            QVERIFY(process.started > 0);
            QVERIFY(!seen.contains(process.pid));
            seen.insert(process.pid);
        }
        // The displayed parents are a separate, shorter observation of the same chain.
        QVERIFY(identity.parents.size() <= 6);
        QVERIFY(identity.lineage.size() >= identity.parents.size() + 1);
    }
    void busProcessIdentifiesOnlyTheConnectionsOwnProcess() {
        const auto bus = QDBusConnection::sessionBus();
        const auto process = identifyBusProcess(bus, bus.baseService());
        QCOMPARE(process.pid, static_cast<quint32>(getpid()));
        QVERIFY(process.started > 0);
        QCOMPARE(process.started, identifyRequester(bus, bus.baseService()).started);
        QVERIFY(identifyBusProcess(bus, "org.freedesktop.DBus").started == 0);
        QVERIFY(identifyBusProcess(bus, ":1.999999").started == 0);
    }
    void executableBasenameIgnoresDirectoryAndReplacedSuffix() {
        QCOMPARE(executableBasename("/opt/bin/claude"), QString("claude"));
        QCOMPARE(executableBasename("/opt/bin/claude (deleted)"), QString("claude"));
        QCOMPARE(executableBasename("claude"), QString("claude"));
        QVERIFY(executableBasename("").isEmpty());
    }
    void disconnectedOwnerCannotApproveCapturedIdentity() {
        const auto bus = QDBusConnection::sessionBus();
        QString owner; RequesterIdentity identity;
        {
            auto peer = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "requester-test");
            owner = peer.baseService(); identity = identifyRequester(bus, owner);
            QVERIFY(identity.started > 0);
        }
        QDBusConnection::disconnectFromBus("requester-test");
        QTRY_VERIFY(!requesterUnchanged(bus, owner, identity));
    }
};
QTEST_GUILESS_MAIN(RequesterIdentityTest)
#include "tst_requester_identity.moc"

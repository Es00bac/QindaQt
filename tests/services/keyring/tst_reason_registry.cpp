// SPDX-License-Identifier: GPL-3.0-or-later
// Pure in-process checks of declared reasons, agent recognition and the
// prompt-context fill-in (ADR-0467). No bus, daemon or /proc access.
#include "prompt_context.h"
#include <QtTest>
using namespace qindaqt::keyring::service;

namespace {
ProcessRef process(quint32 pid, quint64 started, const QString &executable = {}) {
    return ProcessRef{pid, started, executable};
}
RequesterIdentity requesterWith(QList<ProcessRef> lineage) {
    RequesterIdentity requester;
    requester.pid = lineage.first().pid; requester.started = lineage.first().started;
    requester.lineage = std::move(lineage);
    return requester;
}
}

class ReasonRegistryTest final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void normalisesWhitespaceAndTrims() {
        QCOMPARE(*ReasonRegistry::normalise("  Sync the\n mail\tindex \r\n  for Ada  "), QString("Sync the mail index for Ada"));
    }
    void enforcesCharacterAndByteBounds() {
        // Nothing but whitespace normalises to the empty text that withdraws a declaration.
        QVERIFY(ReasonRegistry::normalise("") && ReasonRegistry::normalise("")->isEmpty());
        QVERIFY(ReasonRegistry::normalise(" \n\t ") && ReasonRegistry::normalise(" \n\t ")->isEmpty());
        QVERIFY(ReasonRegistry::normalise(QString(600, 'x')));
        QVERIFY(!ReasonRegistry::normalise(QString(601, 'x')));
        // Whitespace collapses before counting, so padding does not use the budget.
        QVERIFY(ReasonRegistry::normalise(QString(300, ' ') + QString(600, 'x') + QString(300, '\n')));
        // 600 two-byte characters fit; 600 four-byte ones exceed MaxPromptReasonBytes (2048).
        QVERIFY(ReasonRegistry::normalise(QString(600, QChar(0x00e9))));
        const QString emoji = QString::fromUcs4(U"\U0001F600");
        QVERIFY(ReasonRegistry::normalise(emoji.repeated(512)));  // exactly 2048 bytes
        QVERIFY(!ReasonRegistry::normalise(emoji.repeated(513)));
        QVERIFY(!ReasonRegistry::normalise(emoji.repeated(600)));
        QVERIFY(!ReasonRegistry::normalise(QString(QChar(0xd800)))); // lone surrogate cannot be encoded
    }
    void declarationBindsToProcessStartTime() {
        ReasonRegistry registry;
        QVERIFY(registry.declare(":1.5", process(100, 5000, "/usr/bin/tool"), "Why"));
        QVERIFY(registry.resolve({process(100, 5000)}));
        QVERIFY(!registry.resolve({process(100, 5001)}));   // recycled PID
        QVERIFY(!registry.resolve({process(101, 5000)}));
        QVERIFY(!registry.resolve({process(100, 0)}));
        QVERIFY(!registry.resolve({}));
    }
    void sourceNamesExecutableBasenameAndPid() {
        ReasonRegistry registry;
        registry.declare(":1.5", process(321, 9, "/usr/lib/foo/bin/qindaqt-keyringctl"), "Why");
        QCOMPARE(registry.resolve({process(321, 9)})->source, QString("qindaqt-keyringctl (PID 321)"));
        registry.declare(":1.6", process(322, 9), "Why");
        QCOMPARE(registry.resolve({process(322, 9)})->source, QString("process (PID 322)"));
    }
    void unprovableDeclarerIsRefused() {
        ReasonRegistry registry;
        QVERIFY(!registry.declare(":1.5", ProcessRef{}, "Why"));
        QVERIFY(!registry.declare(":1.5", process(100, 0), "Why"));
        QVERIFY(!registry.declare("org.example.Name", process(100, 5), "Why"));
        QCOMPARE(registry.size(), qsizetype(0));
    }
    void emptyReasonWithdrawsOnlyTheCallersOwnDeclaration() {
        ReasonRegistry registry;
        registry.declare(":1.2", process(20, 2), "Older");
        registry.declare(":1.3", process(20, 2), "Newer");
        QVERIFY(registry.declare(":1.3", process(20, 2), ""));                 // withdraw
        QCOMPARE(registry.size(), qsizetype(1));
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Older"));   // the other connection stands
        QVERIFY(registry.declare(":1.3", process(20, 2), " \n\t "));           // idempotent; whitespace-only counts
        QVERIFY(registry.declare(":1.9", ProcessRef{}, ""));                    // nothing to withdraw, still true
        QVERIFY(registry.declare(":1.2", ProcessRef{}, ""));                    // needs no provable process
        QVERIFY(!registry.resolve({process(20, 2)}));
        QCOMPARE(registry.size(), qsizetype(0));
        QVERIFY(!registry.declare("org.example.Name", process(20, 2), ""));     // only unique bus names
        QVERIFY(registry.declare(":1.3", process(20, 2), "Declared again"));    // and a new one works afterwards
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Declared again"));
    }
    void withdrawingFreesALiveSlot() {
        ReasonRegistry registry;
        for (quint32 i = 0; i < 64; ++i) QVERIFY(registry.declare(QString(":1.%1").arg(i), process(1000 + i, 7), "Why"));
        QVERIFY(!registry.declare(":1.64", process(2000, 7), "Why"));
        QVERIFY(registry.declare(":1.5", process(1005, 7), ""));
        QVERIFY(registry.declare(":1.64", process(2000, 7), "Room again"));
    }
    void nearestDeclaringProcessInLineageWins() {
        ReasonRegistry registry;
        registry.declare(":1.1", process(10, 1, "/usr/bin/grandparent"), "Outer task");
        registry.declare(":1.2", process(20, 2, "/usr/bin/parent"), "Inner task");
        const QList<ProcessRef> lineage{process(30, 3), process(20, 2), process(10, 1)};
        QCOMPARE(registry.resolve(lineage)->text, QString("Inner task"));
        registry.forget(":1.2");
        QCOMPARE(registry.resolve(lineage)->text, QString("Outer task"));
        registry.forget(":1.1");
        QVERIFY(!registry.resolve(lineage));
    }
    void descendantOfDeclarerOnlyNotItsParent() {
        ReasonRegistry registry;
        registry.declare(":1.2", process(20, 2), "Child declared");
        QVERIFY(registry.resolve({process(30, 3), process(20, 2), process(10, 1)}));
        QVERIFY(!registry.resolve({process(10, 1)}));                 // the declarer's parent
        QVERIFY(!registry.resolve({process(40, 4), process(10, 1)})); // an unrelated sibling
    }
    void repeatCallReplacesAndFailedCallChangesNothing() {
        ReasonRegistry registry;
        QVERIFY(registry.declare(":1.2", process(20, 2), "First"));
        QVERIFY(registry.declare(":1.2", process(20, 2), "Second"));
        QCOMPARE(registry.size(), qsizetype(1));
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Second"));
        QVERIFY(!registry.declare(":1.2", process(20, 2), QString(601, 'x')));
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Second"));
    }
    void newestConnectionOfOneProcessWins() {
        ReasonRegistry registry;
        registry.declare(":1.2", process(20, 2), "Older");
        registry.declare(":1.3", process(20, 2), "Newer");
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Newer"));
        registry.forget(":1.3");
        QCOMPARE(registry.resolve({process(20, 2)})->text, QString("Older"));
    }
    void sixtyFourLiveDeclarationsThenRefusal() {
        ReasonRegistry registry;
        for (quint32 i = 0; i < 64; ++i)
            QVERIFY(registry.declare(QString(":1.%1").arg(i), process(1000 + i, 7), "Why"));
        QCOMPARE(registry.size(), qsizetype(64));
        QVERIFY(!registry.declare(":1.64", process(2000, 7), "Why"));
        QVERIFY(registry.declare(":1.3", process(1003, 7), "Replacement is always allowed"));
        registry.forget(":1.10");
        QVERIFY(registry.declare(":1.64", process(2000, 7), "Room again"));
        QCOMPARE(registry.size(), qsizetype(64));
    }
    void recognisesEachKnownAgentByBasename() {
        const QList<QPair<QString, QString>> expected{
            {"/opt/bin/claude", "Claude Code"}, {"/usr/bin/codex", "Codex"}, {"/usr/bin/gemini", "Gemini CLI"},
            {"/usr/bin/agy", "Antigravity"}, {"/opt/antigravity/antigravity", "Antigravity"}, {"/usr/bin/hermes", "Hermes"}};
        for (const auto &[path, name] : expected) QCOMPARE(agentForExecutable(path), name);
        QCOMPARE(agentForExecutable("/opt/bin/claude (deleted)"), QString("Claude Code")); // updated while running
    }
    void rejectsLookalikeNames() {
        for (const auto &path : {"", "/usr/bin/Claude", "/usr/bin/claude-code", "/usr/bin/claudex", "/usr/bin/node",
                                 "/home/u/claude/bin/python3", "/usr/bin/gemini-cli"})
            QVERIFY2(agentForExecutable(path).isEmpty(), path);
    }
    void agentIsFirstMatchStartingAtTheRequester() {
        const auto outerOnly = requesterWith({process(3, 3, "/usr/bin/python3"), process(2, 2, "/usr/bin/bash"), process(1, 1, "/usr/bin/codex")});
        QCOMPARE(recognisedAgent(outerOnly), QString("Codex"));
        const auto nested = requesterWith({process(4, 4, "/usr/bin/python3"), process(3, 3, "/opt/bin/claude"), process(2, 2, "/usr/bin/bash"), process(1, 1, "/usr/bin/codex")});
        QCOMPARE(recognisedAgent(nested), QString("Claude Code"));
        const auto self = requesterWith({process(4, 4, "/usr/bin/hermes"), process(1, 1, "/usr/bin/codex")});
        QCOMPARE(recognisedAgent(self), QString("Hermes"));
        QVERIFY(recognisedAgent(requesterWith({process(4, 4, "/usr/bin/python3")})).isEmpty());
        QVERIFY(recognisedAgent(RequesterIdentity{}).isEmpty());
    }
    void promptContextCombinesReasonAndAgentIndependently() {
        ReasonRegistry registry;
        registry.declare(":1.2", process(2, 2, "/usr/bin/bash"), "Fetch mail");
        const auto both = admitPromptContext(registry, requesterWith({process(3, 3, "/usr/bin/python3"), process(2, 2, "/usr/bin/bash"), process(1, 1, "/opt/bin/claude")}));
        QCOMPARE(both.reason, QString("Fetch mail")); QCOMPARE(both.reasonSource, QString("bash (PID 2)")); QCOMPARE(both.agent, QString("Claude Code"));
        const auto agentOnly = admitPromptContext(registry, requesterWith({process(9, 9, "/usr/bin/python3"), process(1, 1, "/opt/bin/claude")}));
        QVERIFY(agentOnly.reason.isEmpty() && agentOnly.reasonSource.isEmpty()); QCOMPARE(agentOnly.agent, QString("Claude Code"));
        const auto none = admitPromptContext(registry, requesterWith({process(9, 9, "/usr/bin/python3")}));
        QVERIFY(none.reason.isEmpty() && none.agent.isEmpty());

        qindaqt::keyring::protocol::PromptMetadata metadata;
        describePromptContext(metadata, both);
        QCOMPARE(metadata.reason, both.reason); QCOMPARE(metadata.reasonSource, both.reasonSource); QCOMPARE(metadata.agent, both.agent);
        // The result must fit QMP3 as is.
        QVERIFY(!qindaqt::keyring::protocol::encodePromptMetadata(metadata).isEmpty());
    }
    void sshFactFillsAgentOrSourceButNeverReplacesEither() {
        ReasonRegistry registry;
        registry.declare(":1.2", process(2, 2, "/usr/bin/bash"), "Fetch mail");
        auto remote = requesterWith({process(3, 3, "/usr/bin/python3"), process(2, 2, "/usr/bin/bash")});
        remote.arrivedOverSsh = true;
        const auto declared = admitPromptContext(registry, remote);
        QCOMPARE(declared.reason, QString("Fetch mail"));
        QCOMPARE(declared.reasonSource, QString("bash (PID 2) (arrived through an SSH login)"));
        QVERIFY(declared.agent.isEmpty());

        auto bare = requesterWith({process(9, 9, "/usr/bin/python3")});
        bare.arrivedOverSsh = true;
        const auto undeclared = admitPromptContext(registry, bare);
        QVERIFY(undeclared.reason.isEmpty() && undeclared.reasonSource.isEmpty());
        QCOMPARE(undeclared.agent, QString("A remote SSH session"));

        auto agent = requesterWith({process(9, 9, "/usr/bin/python3"), process(1, 1, "/opt/bin/claude")});
        agent.arrivedOverSsh = true;
        QCOMPARE(admitPromptContext(registry, agent).agent, QString("Claude Code"));

        bare.arrivedOverSsh = false;
        QVERIFY(admitPromptContext(registry, bare).agent.isEmpty());
        // Both annotated forms must still fit QMP3.
        qindaqt::keyring::protocol::PromptMetadata metadata;
        describePromptContext(metadata, declared);
        QVERIFY(!qindaqt::keyring::protocol::encodePromptMetadata(metadata).isEmpty());
    }
};
QTEST_APPLESS_MAIN(ReasonRegistryTest)
#include "tst_reason_registry.moc"

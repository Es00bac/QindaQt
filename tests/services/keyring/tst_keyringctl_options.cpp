// SPDX-License-Identifier: GPL-3.0-or-later
#include "options.h"
#include <QtTest>
using namespace qindaqt::keyring::ctl;

namespace {
Options parse(std::initializer_list<const char *> arguments) {
    std::vector<const char *> argv{"qindaqt-keyringctl"};
    argv.insert(argv.end(), arguments.begin(), arguments.end());
    return parseOptions(static_cast<int>(argv.size()), argv.data());
}
}

class KeyringctlOptionsTest final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void runTakesReasonAndEverythingAfterDoubleDash() {
        const auto o = parse({"run", "--reason", "Index mail", "--", "mail-sync", "--reason", "not ours", "-x"});
        QVERIFY(o.error.isEmpty()); QCOMPARE(o.verb, Verb::Run); QCOMPARE(o.reason, QString("Index mail"));
        QCOMPARE(o.command, (std::vector<std::string>{"mail-sync", "--reason", "not ours", "-x"}));
    }
    void inlineReasonAndOptionOrder() {
        const auto o = parse({"run", "--reason=Why not", "--", "true"});
        QVERIFY(o.error.isEmpty()); QCOMPARE(o.reason, QString("Why not"));
        const auto u = parse({"unlock", "--reason", "--looks-like-an-option"});
        QVERIFY(u.error.isEmpty()); QCOMPARE(u.reason, QString("--looks-like-an-option"));
    }
    void commandBytesArePreservedExactly() {
        const auto o = parse({"run", "--reason", "x", "--", "printf", "\xff\xfe odd"});
        QCOMPARE(o.command.back(), std::string("\xff\xfe odd"));
    }
    void unlockLockStatusVerbs() {
        QCOMPARE(parse({"unlock", "--reason", "Open it"}).verb, Verb::Unlock);
        QCOMPARE(parse({"lock"}).verb, Verb::Lock);
        QCOMPARE(parse({"status"}).verb, Verb::Status);
        QVERIFY(parse({"lock"}).error.isEmpty() && parse({"status"}).error.isEmpty());
    }
    void helpIsNotAnError() {
        for (const auto &o : {parse({"--help"}), parse({"-h"}), parse({"help"}), parse({"run", "--help"})}) {
            QVERIFY(o.error.isEmpty()); QCOMPARE(o.verb, Verb::Help);
        }
        QVERIFY(usageText().contains("--reason"));
    }
    void reasonIsRequiredForRunAndUnlock() {
        QVERIFY(!parse({"run", "--", "true"}).error.isEmpty());
        QVERIFY(!parse({"run", "--reason", "   ", "--", "true"}).error.isEmpty());
        QVERIFY(!parse({"unlock"}).error.isEmpty());
        QVERIFY(!parse({"unlock", "--reason"}).error.isEmpty());
    }
    void misuseIsReported() {
        QVERIFY(!parse({}).error.isEmpty());
        QVERIFY(!parse({"frobnicate"}).error.isEmpty());
        QVERIFY(!parse({"run", "--reason", "x"}).error.isEmpty());         // no command
        QVERIFY(!parse({"run", "--reason", "x", "--"}).error.isEmpty());   // empty command
        QVERIFY(!parse({"run", "--reason", "x", "true"}).error.isEmpty()); // command without --
        QVERIFY(!parse({"lock", "--reason", "x"}).error.isEmpty());
        QVERIFY(!parse({"status", "extra"}).error.isEmpty());
        QVERIFY(!parse({"unlock", "--reason", "a", "--reason", "b"}).error.isEmpty());
        QVERIFY(!parse({"unlock", "--reason", "a", "--", "true"}).error.isEmpty());
    }
};
QTEST_APPLESS_MAIN(KeyringctlOptionsTest)
#include "tst_keyringctl_options.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/compositor/shellpanelclientpolicy.h"

#include <QHash>
#include <QTest>

using namespace QindaQt::Compositor;

namespace {
const QString InstalledShell = QStringLiteral("/usr/bin/qindaqt-shell");
constexpr qint64 RealShellPid = 4242;
constexpr qint64 ImpostorPid = 5151;

ShellPanelClientPolicy policyWith(const QHash<qint64, QString> &exes, bool development = false)
{
    return ShellPanelClientPolicy(InstalledShell, development,
        [exes](qint64 pid) { return exes.value(pid); });
}

// Mirrors the adapter: admitted is decided per client by the policy, then the
// selection runs over the committed dock candidates.
std::optional<qint64> ownerFor(const ShellPanelClientPolicy &policy, const QList<qint64> &pids)
{
    QList<ShellPanelCandidate> candidates;
    for (const qint64 pid : pids) {
        candidates.append({pid, policy.admits(pid)});
    }
    return selectShellPanelOwner(candidates);
}
} // namespace

// ADR-0453: layer-shell scope strings are client-chosen; only the executable
// identifies the shell.
class ShellPanelClientPolicyTest final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    // Test builds admit the nested proof's probe in addition to the installed
    // shell; an unset fixture admits nothing extra.
    void fixtureExecutableIsAdmittedOnlyWhenSet()
    {
        const QString probe = QStringLiteral("/build/tests/compositor/probe");
        auto policy = policyWith({{RealShellPid, InstalledShell}, {ImpostorPid, probe}});
        QVERIFY(!policy.admits(ImpostorPid));
        policy.admitFixtureExecutable(probe);
        QVERIFY(policy.admits(ImpostorPid));
        QVERIFY(policy.admits(RealShellPid));
    }

    void installedShellIsAdmitted()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell}});
        QVERIFY(policy.admits(RealShellPid));
    }

    void shellSurvivingAnUpgradeIsStillAdmitted()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell + QStringLiteral(" (deleted)")}});
        QVERIFY(policy.admits(RealShellPid));
    }

    void otherExecutablesAreRefused()
    {
        const auto policy = policyWith({
            {ImpostorPid, QStringLiteral("/tmp/evil/qindaqt-shell")},
            {6001, QStringLiteral("/home/u/build/qindaqt-shell")},
            {6002, QStringLiteral("/usr/bin/qindaqt-shell-evil")},
            {6003, QStringLiteral("/usr/bin/other")},
            {6004, QStringLiteral("/tmp/qindaqt-shell (deleted)")},
        });
        for (const qint64 pid : {ImpostorPid, qint64(6001), qint64(6002), qint64(6003), qint64(6004)}) {
            QVERIFY2(!policy.admits(pid), qPrintable(QString::number(pid)));
        }
    }

    void unreadableOrInitPidsAreRefused()
    {
        const auto policy = policyWith({});
        QVERIFY(!policy.admits(RealShellPid));   // exe unreadable
        QVERIFY(!policy.admits(0));
        QVERIFY(!policy.admits(1));
        QVERIFY(!policy.admits(-5));
        const ShellPanelClientPolicy noPath(QString(), false,
            [](qint64) { return QStringLiteral("/usr/bin/qindaqt-shell"); });
        QVERIFY(!noPath.admits(RealShellPid));
    }

    void developmentSessionAdmitsHarnessPanels()
    {
        const auto policy = policyWith({{ImpostorPid, QStringLiteral("/build/probe")}}, true);
        QVERIFY(policy.admits(ImpostorPid));
        QVERIFY(!policy.admits(1));
    }

    void impostorCannotJamTheRealDock()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell},
                                        {ImpostorPid, QStringLiteral("/tmp/evil")}});
        QCOMPARE(ownerFor(policy, {RealShellPid, ImpostorPid}), std::optional<qint64>(RealShellPid));
        QCOMPARE(ownerFor(policy, {ImpostorPid, RealShellPid}), std::optional<qint64>(RealShellPid));
    }

    void impostorCannotCaptureAuthorityWhenDockIsAbsent()
    {
        const auto policy = policyWith({{ImpostorPid, QStringLiteral("/tmp/evil")}});
        QCOMPARE(ownerFor(policy, {ImpostorPid}), std::nullopt);
        QCOMPARE(ownerFor(policy, {}), std::nullopt);
    }

    void impostorWithBadPidDoesNotDenyTheRealDock()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell}});
        QCOMPARE(ownerFor(policy, {1, RealShellPid}), std::optional<qint64>(RealShellPid));
    }

    void realShellPanelsFromOneProcessShareAuthority()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell}});
        QCOMPARE(ownerFor(policy, {RealShellPid, RealShellPid}), std::optional<qint64>(RealShellPid));
    }

    void twoAdmittedProcessesStillDeny()
    {
        const auto policy = policyWith({{RealShellPid, InstalledShell}, {7000, InstalledShell}});
        QCOMPARE(ownerFor(policy, {RealShellPid, 7000}), std::nullopt);
        QCOMPARE(selectShellPanelOwner({{1, true}}), std::nullopt);
    }

    void procExecutableResolvesThisProcess()
    {
        const QString self = ShellPanelClientPolicy::procExecutable(QCoreApplication::applicationPid());
        QVERIFY(!self.isEmpty());
        QVERIFY(self.endsWith(QStringLiteral("qindaqt_shell_panel_client_policy_tests")));
        QVERIFY(ShellPanelClientPolicy::procExecutable(0).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ShellPanelClientPolicyTest)
#include "tst_shellpanelclientpolicy.moc"

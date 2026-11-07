// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/compositor/windowinventoryaccess.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QTest>

using namespace QindaQt::Compositor;

namespace {

class FakeCredentials final : public ShellWindowCredentialSource
{
public:
    std::optional<qint64> processIdForUniqueName(const QString &name) const override
    {
        const auto it = pids.constFind(name);
        return it == pids.constEnd() ? std::nullopt : std::optional<qint64>(*it);
    }
    QHash<QString, qint64> pids;
};

class FakePanelOwner final : public ShellPanelOwnerSource
{
public:
    std::optional<qint64> shellPanelProcessId() const override { return pid; }
    std::optional<qint64> pid;
};

} // namespace

// ADR-0452: Windows() carries captions and topology; ADR-0073 forbids handing
// them to every session-bus peer.
class WindowInventoryAccessTest final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void unrelatedPeerIsDeniedInProduction()
    {
        FakeCredentials credentials;
        credentials.pids.insert(QStringLiteral(":1.9"), 777);
        FakePanelOwner owner;
        owner.pid = 4242;
        const WindowInventoryAccess access(false, credentials, owner);
        QVERIFY(!access.admits(QStringLiteral(":1.9")));
    }

    void shellPanelOwnerIsAdmitted()
    {
        FakeCredentials credentials;
        credentials.pids.insert(QStringLiteral(":1.5"), 4242);
        FakePanelOwner owner;
        owner.pid = 4242;
        const WindowInventoryAccess access(false, credentials, owner);
        QVERIFY(access.admits(QStringLiteral(":1.5")));
    }

    void failsClosedWithoutAuthority()
    {
        FakeCredentials credentials;
        FakePanelOwner owner;
        const WindowInventoryAccess access(false, credentials, owner);
        // No panel owner at all, then an owner but unresolvable credentials,
        // then a well-known name and an init-level owner.
        QVERIFY(!access.admits(QStringLiteral(":1.5")));
        owner.pid = 4242;
        QVERIFY(!access.admits(QStringLiteral(":1.5")));
        credentials.pids.insert(QStringLiteral("org.example.Peer"), 4242);
        QVERIFY(!access.admits(QStringLiteral("org.example.Peer")));
        owner.pid = 1;
        credentials.pids.insert(QStringLiteral(":1.6"), 1);
        QVERIFY(!access.admits(QStringLiteral(":1.6")));
        QVERIFY(!access.admits(QString()));
    }

    void developmentSessionAdmitsHarnessPeers()
    {
        FakeCredentials credentials;
        FakePanelOwner owner;
        const WindowInventoryAccess access(true, credentials, owner);
        QVERIFY(access.admits(QStringLiteral(":1.9")));
    }
    // A non-admitted peer (QindaMouse's profile tracker) still learns the
    // focused application's id, and nothing else.
    void peerViewKeepsOnlyTheFocusedApplicationId()
    {
        const QJsonArray windows{
            QJsonObject{{QStringLiteral("applicationId"), QStringLiteral("org.mozilla.firefox")},
                        {QStringLiteral("caption"), QStringLiteral("Bank - Private")},
                        {QStringLiteral("active"), false},
                        {QStringLiteral("x"), 10}},
            QJsonObject{{QStringLiteral("applicationId"), QStringLiteral("qqterm")},
                        {QStringLiteral("caption"), QStringLiteral("~/secret")},
                        {QStringLiteral("active"), true},
                        {QStringLiteral("x"), 20}}};
        const QJsonArray view = WindowInventoryAccess::peerView(windows);
        QCOMPARE(view.size(), 1);
        const QJsonObject focused = view.first().toObject();
        QCOMPARE(focused.keys(), (QStringList{QStringLiteral("active"), QStringLiteral("applicationId")}));
        QCOMPARE(focused.value(QStringLiteral("applicationId")).toString(), QStringLiteral("qqterm"));
        QVERIFY(focused.value(QStringLiteral("active")).toBool());
        QVERIFY(WindowInventoryAccess::peerView(QJsonArray{windows.first()}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(WindowInventoryAccessTest)
#include "tst_windowinventoryaccess.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
// NodeWatch: open/close notifications for controller nodes must follow the
// node that currently has each path, across the delete-and-recreate of a
// reconnect, and must never report watches the runtime itself removed.
#include "node_watch_p.h"
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
using QindaQt::Controllers::NodeWatch;

class NodeWatchTest final : public QObject {
    Q_OBJECT
    static bool create(const QString &path) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly);
    }
    // Opens and closes `path` as a game probing the pad would.
    static bool touch(const QString &path) {
        QFile file(path);
        return file.open(QIODevice::ReadOnly);
    }
    // An event the watch should not report would arrive at once; 150 ms of
    // silence is ample, while a missing event fails the waiting check.
    static constexpr int QuietMs = 150;
private Q_SLOTS:
    void recreatedNodeAtTheSamePathIsWatchedAgain() {
        QTemporaryDir dir; const auto node = dir.filePath("event77");
        QVERIFY(create(node));
        NodeWatch watch; QSignalSpy activity(&watch, &NodeWatch::activity);
        watch.track({node});
        QCOMPARE(watch.watched(), QSet<QString>{node});
        QVERIFY(touch(node)); QVERIFY(activity.wait());
        // Disconnect: the kernel drops the watch with the deleted inode.
        QVERIFY(QFile::remove(node)); QVERIFY(activity.wait());
        QTRY_VERIFY(watch.watched().isEmpty());
        // Reconnect: same path, new inode. Rediscovery tracks the same set.
        QVERIFY(create(node)); activity.clear();
        watch.track({node});
        QCOMPARE(watch.watched(), QSet<QString>{node});
        QVERIFY(touch(node)); QVERIFY(activity.wait());
    }
    void trackingTheSameNodesAgainKeepsOneWatchAndStaysQuiet() {
        QTemporaryDir dir; const auto node = dir.filePath("hidraw4");
        QVERIFY(create(node));
        NodeWatch watch; QSignalSpy activity(&watch, &NodeWatch::activity);
        for (int poll = 0; poll < 3; ++poll) watch.track({node});
        QCOMPARE(watch.watched(), QSet<QString>{node});
        QVERIFY(!activity.wait(QuietMs));
        QVERIFY(touch(node)); QVERIFY(activity.wait());
    }
    void untrackedNodesAreUnwatchedWithoutReportingTheRemoval() {
        QTemporaryDir dir; const auto kept = dir.filePath("event77"), dropped = dir.filePath("js0");
        QVERIFY(create(kept)); QVERIFY(create(dropped));
        NodeWatch watch; QSignalSpy activity(&watch, &NodeWatch::activity);
        watch.track({kept, dropped});
        watch.track({kept});
        QCOMPARE(watch.watched(), QSet<QString>{kept});
        QVERIFY(!activity.wait(QuietMs));
        QVERIFY(touch(dropped)); QVERIFY(!activity.wait(QuietMs));
        QVERIFY(touch(kept)); QVERIFY(activity.wait());
        activity.clear(); watch.track({});
        QVERIFY(watch.watched().isEmpty());
        QVERIFY(touch(kept)); QVERIFY(!activity.wait(QuietMs));
    }
    void nodeMissingAtDiscoveryIsWatchedOnceItExists() {
        QTemporaryDir dir; const auto node = dir.filePath("event78");
        NodeWatch watch; QSignalSpy activity(&watch, &NodeWatch::activity);
        watch.track({node});
        QVERIFY(watch.watched().isEmpty());
        QVERIFY(create(node));
        watch.track({node});
        QCOMPARE(watch.watched(), QSet<QString>{node});
        QVERIFY(touch(node)); QVERIFY(activity.wait());
    }
};
QTEST_GUILESS_MAIN(NodeWatchTest)
#include "tst_controller_node_watch.moc"

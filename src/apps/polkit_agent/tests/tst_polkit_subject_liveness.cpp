// SPDX-License-Identifier: GPL-3.0-or-later
#include "polkit_subject_liveness.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace QindaQt::Apps::PolkitAgent;

class PolkitSubjectLivenessTest final : public QObject {
    Q_OBJECT
private:
    static void writeStat(const QTemporaryDir &root, int pid, const QByteArray &stat)
    {
        QVERIFY(QDir(root.path()).mkpath(QString::number(pid)));
        QFile f(QStringLiteral("%1/%2/stat").arg(root.path()).arg(pid));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(stat);
    }
private Q_SLOTS:
    void parsesStartTimeAfterCommWithSpacesAndParens()
    {
        QTemporaryDir root;
        writeStat(root, 42,
                  "42 (we) ird)) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 20\n");
        QCOMPARE(processStartTicks(root.path(), 42), quint64(987654));
    }
    void deadOrReusedPidIsNotAlive()
    {
        QTemporaryDir root;
        writeStat(root, 7, "7 (x) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 500 20\n");
        QVERIFY(isProcessStillAlive(root.path(), 7, 500));
        QVERIFY(!isProcessStillAlive(root.path(), 7, 501)); // pid reused
        QVERIFY(!isProcessStillAlive(root.path(), 8, 500)); // gone
    }
    void unknownSubjectCountsAsAlive()
    {
        QTemporaryDir root;
        QVERIFY(isProcessStillAlive(root.path(), -1, 0));
        QVERIFY(isProcessStillAlive(root.path(), 99, 0));
    }
};

QTEST_MAIN(PolkitSubjectLivenessTest)
#include "tst_polkit_subject_liveness.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
// Bug hunt 2026-11-07: when pkexec could not be started the writer never
// completed the request, so every later save failed with "Another change is
// still being saved" until Settings restarted.
#include "pkexec_sddm_config_writer.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace QindaQt::Apps::SettingsLoginScreen;

class PkexecSddmConfigWriterTest final : public QObject {
  Q_OBJECT
  static SddmOwnedChangeSet themeChange() {
    SddmOwnedChangeSet changes;
    changes.theme = QStringLiteral("qinda");
    return changes;
  }
private Q_SLOTS:
  void aLauncherThatCannotStartFailsTheRequestAndFreesTheWriter() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PkexecSddmConfigWriter writer(dir.filePath(QStringLiteral("no-such-pkexec")),
                                  QStringLiteral("/nonexistent/helper"));
    QSignalSpy finished(&writer, &SddmConfigWriteClient::writeFinished);
    writer.write(themeChange());
    QTRY_COMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toBool(), false);
    QVERIFY(finished.at(0).at(1).toString().contains(QStringLiteral("could not be started")));
    QVERIFY(!writer.writeInFlight());
    // The next save is attempted, not refused as "still being saved".
    writer.write(themeChange());
    QTRY_COMPARE(finished.count(), 2);
    QVERIFY(!finished.at(1).at(1).toString().contains(QStringLiteral("still being saved")));
  }
  void aLauncherThatExitsStillReportsItsExitCode() {
    // /bin/false starts, ignores the helper argument and exits 1.
    PkexecSddmConfigWriter writer(QStringLiteral("/bin/false"), QStringLiteral("helper"));
    QSignalSpy finished(&writer, &SddmConfigWriteClient::writeFinished);
    writer.write(themeChange());
    QTRY_COMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toBool(), false);
    QVERIFY(finished.at(0).at(1).toString().contains(QStringLiteral("code 1")));
    QVERIFY(!writer.writeInFlight());
  }
};

QTEST_GUILESS_MAIN(PkexecSddmConfigWriterTest)
#include "tst_pkexec_sddm_config_writer.moc"

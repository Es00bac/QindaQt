// SPDX-License-Identifier: GPL-3.0-or-later

// A second Audio1 process finding the name held by a live sibling must report
// NameAlreadyOwned, so app/main.cpp exits 0 and systemd's Restart=on-failure
// settles. RequestName answers EXISTS as a result code rather than a D-Bus
// error, so a check on the error name alone never saw it and the duplicate
// exited 1 in a restart loop.

#include "support/fake_audio_backend.h"
#include <qindaqt/services/audio_service/resident_audio_service.h>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusConnectionInterface>
#include <QtTest>

using namespace QindaQt::Audio;
using namespace QindaQt::Tests;

class AudioServiceNameOwnershipTests final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();
    void aNameHeldByASiblingIsReportedAsAlreadyOwned();

private:
    QTemporaryDir m_files;
    QProcess m_daemon;
    QString m_address;
};

void AudioServiceNameOwnershipTests::initTestCase()
{
    QVERIFY(m_files.isValid());
    // Every persisted input stays private to this run.
    for (const char *key : {"QINDAQT_AUDIO_PRESET_DIR", "QINDAQT_AUDIO_MACRO_PATH",
                            "QINDAQT_AUDIO_VBAN_PATH", "QINDAQT_AUDIO_LATENCY_PATH"}) {
        qputenv(key, m_files.filePath(QString::fromLatin1(key)).toUtf8());
    }
    m_daemon.start(QStringLiteral("dbus-daemon"),
                   {QStringLiteral("--session"), QStringLiteral("--nofork"),
                    QStringLiteral("--nopidfile"), QStringLiteral("--print-address=1")});
    QVERIFY(m_daemon.waitForStarted(5'000) && m_daemon.waitForReadyRead(5'000));
    m_address = QString::fromUtf8(m_daemon.readLine()).trimmed();
    QVERIFY(!m_address.isEmpty());
}

void AudioServiceNameOwnershipTests::cleanupTestCase()
{
    m_daemon.terminate();
    if (!m_daemon.waitForFinished(2'000)) {
        m_daemon.kill();
        m_daemon.waitForFinished(2'000);
    }
}

void AudioServiceNameOwnershipTests::aNameHeldByASiblingIsReportedAsAlreadyOwned()
{
    const QString serviceName = QStringLiteral("org.qindaqt.AudioOwnershipTest");
    QDBusConnection sibling =
        QDBusConnection::connectToBus(m_address, QStringLiteral("audio-sibling"));
    QDBusConnection candidate =
        QDBusConnection::connectToBus(m_address, QStringLiteral("audio-candidate"));
    QVERIFY(sibling.isConnected() && candidate.isConnected());
    QVERIFY(sibling.registerService(serviceName));
    {
        ResidentAudioService service(std::make_unique<FakeAudioBackend>(), candidate, serviceName,
                                     nullptr, m_files.filePath(QStringLiteral("console.json")));
        QCOMPARE(service.start(), ServiceStartStatus::NameAlreadyOwned);
        QVERIFY(!service.isRunning());
    }
    // The sibling still owns the name; the refused candidate took nothing.
    QCOMPARE(candidate.interface()->serviceOwner(serviceName).value(), sibling.baseService());
    QVERIFY(sibling.unregisterService(serviceName));
    {
        ResidentAudioService service(std::make_unique<FakeAudioBackend>(), candidate, serviceName,
                                     nullptr, m_files.filePath(QStringLiteral("console.json")));
        QCOMPARE(service.start(), ServiceStartStatus::Started);
        service.stop();
    }
    QDBusConnection::disconnectFromBus(QStringLiteral("audio-sibling"));
    QDBusConnection::disconnectFromBus(QStringLiteral("audio-candidate"));
}

QTEST_GUILESS_MAIN(AudioServiceNameOwnershipTests)

#include "tst_audio_service_name_ownership.moc"

// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/platform/system_telemetry/system_telemetry.h>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
using namespace QindaQt::Platform::Telemetry;
namespace {
struct Fixture {
  QTemporaryDir directory;
  ReaderRoots roots{directory.path() + "/proc", directory.path() + "/sys"};
  void write(const QString &path, const QByteArray &text) {
    const auto target = directory.path() + '/' + path;
    QVERIFY(QDir().mkpath(QFileInfo(target).path()));
    QFile file(target); QVERIFY(file.open(QIODevice::WriteOnly)); QCOMPARE(file.write(text), text.size());
  }
  void seed() {
    write("proc/stat", "cpu 100 0 100 800 0 0 0 0 100 0\ncpu0 50 0 50 400 0 0 0 0\n");
    write("proc/meminfo", "MemTotal: 8192 kB\nMemAvailable: 2048 kB\nSwapTotal: 4096 kB\nSwapFree: 1024 kB\n");
    write("proc/loadavg", "0.20 0.30 0.40 1/400 400\n"); write("proc/uptime", "100.5 20.0\n");
    write("proc/net/route", "Iface Destination Gateway Flags RefCnt Use Metric Mask\nwlan0 00000000 0100007F 0003 0 0 600 00000000\n");
    write("proc/net/dev", "lo: 9999 0 0 0 0 0 0 0 9999 0\nwlan0: 100 0 0 0 0 0 0 0 200 0\nveth0: 99999 0 0 0 0 0 0 0 99999 0\n");
    QVERIFY(QDir().mkpath(roots.sys + "/block/nvme0n1/device"));
    write("proc/diskstats", "259 0 nvme0n1 1 0 100 0 1 0 200 0\n259 1 nvme0n1p1 1 0 500 0 1 0 500 0\n");
    write("sys/class/hwmon/hwmon0/name", "k10temp\n"); write("sys/class/hwmon/hwmon0/temp1_input", "52000\n");
    write("sys/class/drm/card1/device/vendor", "0x1002\n");
    write("sys/class/drm/card1/device/gpu_busy_percent", "31\n");
    write("sys/class/drm/card1/device/mem_info_vram_used", "1048576\n");
    write("sys/class/drm/card1/device/mem_info_vram_total", "8388608\n");
    write("sys/class/power_supply/BAT0/type", "Battery\n");
    write("sys/class/power_supply/BAT0/scope", "System\n");
    write("sys/class/power_supply/BAT0/capacity", "54\n");
    write("sys/class/power_supply/BAT0/status", "Discharging\n");
    write("sys/class/power_supply/BAT0/power_now", "12000000\n");
  }
  void advance() {
    write("proc/stat", "cpu 150 0 100 850 0 0 0 0 100 0\ncpu0 75 0 50 425 0 0 0 0\n");
    write("proc/net/dev", "lo: 999999 0 0 0 0 0 0 0 999999 0\nwlan0: 1124 0 0 0 0 0 0 0 1224 0\nveth0: 99999999 0 0 0 0 0 0 0 99999999 0\n");
    write("proc/diskstats", "259 0 nvme0n1 1 0 102 0 1 0 204 0\n259 1 nvme0n1p1 1 0 1500 0 1 0 2500 0\n");
  }
};
}
class TelemetryTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void serviceOwnedBatteryDoesNotReadFirmwareSensors() {
    Fixture f; f.seed(); f.roots.batteryViaSysfs=false;
    LinuxTelemetryReader reader(f.roots); const auto sample=reader.sample(1000);
    QVERIFY(!sample.contains("batteryPercent")); QVERIFY(!sample.contains("batteryState"));
    QVERIFY(!sample.contains("batteryPowerWatts"));
    QCOMPARE(sample.value("cpuTemperatureCelsius").toDouble(),52.0);
  }
  void realCounterDeltasAndDeviceBoundaries() {
    Fixture f; f.seed(); LinuxTelemetryReader reader(f.roots);
    const auto first = reader.sample(1000);
    QVERIFY(!first.contains("cpuUsagePercent")); QVERIFY(!first.contains("networkReceiveBytesPerSecond"));
    QCOMPARE(first.value("memoryUsedBytes").toULongLong(), 6291456ULL);
    QCOMPARE(first.value("batteryPercent").toDouble(), 54.0);
    QCOMPARE(first.value("batteryPowerWatts").toDouble(), 12.0);
    QCOMPARE(first.value("cpuTemperatureCelsius").toDouble(), 52.0);
    QCOMPARE(first.value("gpus").toList().first().toMap().value("usagePercent").toDouble(), 31.0);
    f.advance(); const auto second = reader.sample(2000);
    QCOMPARE(second.value("cpuUsagePercent").toDouble(), 50.0);
    QCOMPARE(second.value("networkInterface").toString(), "wlan0");
    QCOMPARE(second.value("networkReceiveBytesPerSecond").toDouble(), 1024.0);
    QCOMPARE(second.value("networkTransmitBytesPerSecond").toDouble(), 1024.0);
    const auto disks = second.value("disks").toList(); QCOMPARE(disks.size(), 1);
    QCOMPARE(disks.first().toMap().value("readBytesPerSecond").toDouble(), 1024.0);
    QCOMPARE(disks.first().toMap().value("writeBytesPerSecond").toDouble(), 2048.0);
  }
  void missingMalformedResetAndSuspendAreUnknown() {
    Fixture f; f.seed(); LinuxTelemetryReader reader(f.roots); reader.sample(1000);
    f.advance(); const auto afterSleep = reader.sample(20000);
    QVERIFY(!afterSleep.contains("cpuUsagePercent")); QVERIFY(!afterSleep.contains("networkReceiveBytesPerSecond"));
    f.write("proc/stat", "cpu 1 0 0 0 0 0 0 0\n");
    f.write("proc/net/dev", "wlan0: 1 0 0 0 0 0 0 0 1 0\n");
    f.write("sys/class/drm/card1/device/gpu_busy_percent", "65535\n");
    f.write("sys/class/hwmon/hwmon0/temp1_input", "not-a-reading\n");
    const auto reset = reader.sample(21000);
    QVERIFY(!reset.contains("cpuUsagePercent")); QVERIFY(!reset.contains("networkReceiveBytesPerSecond"));
    QVERIFY(!reset.contains("cpuTemperatureCelsius"));
    QVERIFY(!reset.value("gpus").toList().first().toMap().contains("usagePercent"));
    Fixture empty; LinuxTelemetryReader absent(empty.roots); const auto unknown = absent.sample(0);
    QVERIFY(!unknown.contains("memoryTotalBytes")); QVERIFY(!unknown.contains("batteryPercent"));
  }
  void deviceBatteryIsNotLaptopBattery() {
    Fixture f;
    f.write("sys/class/power_supply/gamepad/type", "Battery\n");
    f.write("sys/class/power_supply/gamepad/scope", "Device\n");
    f.write("sys/class/power_supply/gamepad/capacity", "99\n");
    LinuxTelemetryReader reader(f.roots); QVERIFY(!reader.sample(1000).contains("batteryPercent"));
  }
  void workerCoalescesAndRetiresAcrossRestart() {
    Fixture f; f.seed(); SystemTelemetry model(f.roots);
    QCOMPARE(model.sampleAgeMilliseconds(),qint64(-1));
    QSignalSpy age(&model,&SystemTelemetry::sampleAgeChanged);
    model.start(500);
    for (int i = 0; i < 500; ++i) model.refresh();
    QTRY_VERIFY(model.readings().contains("memoryTotalBytes"));
    QVERIFY(model.sampleAgeMilliseconds()>=0); QVERIFY(model.fresh()); QVERIFY(!age.isEmpty());
    QVERIFY(model.running()); model.stop(); QVERIFY(!model.running()); QVERIFY(model.readings().isEmpty());
    QCOMPARE(model.sampleAgeMilliseconds(),qint64(-1)); QVERIFY(!model.fresh());
    model.start(500); QTRY_VERIFY(model.readings().contains("batteryPercent"));
    model.stop(); QTest::qWait(25); QVERIFY(model.readings().isEmpty());
  }
};
QTEST_GUILESS_MAIN(TelemetryTests)
#include "tst_system_telemetry.moc"

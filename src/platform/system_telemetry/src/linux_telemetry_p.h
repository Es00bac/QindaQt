// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/platform/system_telemetry/system_telemetry.h>
#include <QMap>
#include <QVector>
#include <optional>
namespace QindaQt::Platform::Telemetry {
QByteArray readBounded(const QString &path, qint64 limit = 65536);
std::optional<quint64> readUnsigned(const QString &path);
struct CpuCounter { quint64 total = 0, idle = 0; };
struct IoCounter { quint64 read = 0, write = 0; };
struct CounterSample {
  QMap<QString, CpuCounter> cpus;
  QMap<QString, IoCounter> interfaces;
  QMap<QString, IoCounter> disks;
  QString defaultInterface;
};
CounterSample readProc(const ReaderRoots &, QVariantMap *values);
struct GpuPaths { QString name, directory, temperature; };
class SensorReader final {
public:
  explicit SensorReader(const QString &sys, bool batteryViaSysfs);
  QVariantMap sample() const;
private:
  QString m_cpuTemperature, m_cpuFrequency, m_battery;
  QVector<GpuPaths> m_gpus;
};
}

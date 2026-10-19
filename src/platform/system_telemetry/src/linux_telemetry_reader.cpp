// SPDX-License-Identifier: LGPL-3.0-or-later
#include "linux_telemetry_p.h"
#include <QElapsedTimer>
#include <algorithm>
namespace QindaQt::Platform::Telemetry {
class LinuxTelemetryReader::Private {
public:
  explicit Private(ReaderRoots r) : roots(std::move(r)), sensors(roots.sys,roots.batteryViaSysfs) {}
  ReaderRoots roots;
  SensorReader sensors;
  CounterSample previous;
  qint64 previousTime = -1;
};
LinuxTelemetryReader::LinuxTelemetryReader(ReaderRoots roots) : d(std::make_unique<Private>(std::move(roots))) {}
LinuxTelemetryReader::~LinuxTelemetryReader() = default;
QVariantMap LinuxTelemetryReader::sample(qint64 bootMilliseconds) {
  QElapsedTimer cost; cost.start();
  // Counter timestamps stay close to the proc read; a slower sensor driver
  // must not distort network/disk rates or block the renderer.
  QVariantMap values;
  const auto current = readProc(d->roots, &values);
  const auto sensors = d->sensors.sample();
  for (auto it = sensors.cbegin(); it != sensors.cend(); ++it) values.insert(it.key(), it.value());
  const auto elapsed = bootMilliseconds - d->previousTime;
  const bool interval = d->previousTime >= 0 && elapsed > 0 && elapsed <= 10000;
  QVariantList cores;
  for (auto it = current.cpus.cbegin(); it != current.cpus.cend(); ++it) {
    const auto old = d->previous.cpus.constFind(it.key());
    QVariantMap row{{"name", it.key()}};
    if (interval && old != d->previous.cpus.cend() && it->total > old->total && it->idle >= old->idle) {
      const auto total = it->total - old->total, idle = it->idle - old->idle;
      if (idle <= total) {
        const auto usage = 100.0 * double(total - idle) / double(total);
        row.insert("usagePercent", usage);
        if (it.key() == "cpu") values.insert("cpuUsagePercent", usage);
      }
    }
    if (it.key() != "cpu") cores.append(row);
  }
  values.insert("cpuCores", cores);
  const auto rates = [interval, elapsed](const IoCounter &now, const IoCounter &old, QVariantMap *map,
                                      const QString &readKey, const QString &writeKey) {
    if (!interval || now.read < old.read || now.write < old.write) return;
    map->insert(readKey, double(now.read - old.read) * 1000.0 / double(elapsed));
    map->insert(writeKey, double(now.write - old.write) * 1000.0 / double(elapsed));
  };
  if (!current.defaultInterface.isEmpty() && current.defaultInterface == d->previous.defaultInterface &&
      current.interfaces.contains(current.defaultInterface) && d->previous.interfaces.contains(current.defaultInterface))
    rates(current.interfaces.value(current.defaultInterface), d->previous.interfaces.value(current.defaultInterface),
          &values, "networkReceiveBytesPerSecond", "networkTransmitBytesPerSecond");
  QVariantList disks;
  for (auto it = current.disks.cbegin(); it != current.disks.cend(); ++it) {
    QVariantMap row{{"name", it.key()}};
    if (d->previous.disks.contains(it.key())) rates(it.value(), d->previous.disks.value(it.key()),
        &row, "readBytesPerSecond", "writeBytesPerSecond");
    disks.append(row);
  }
  values.insert("disks", disks);
  values.insert("sampleBootMilliseconds", bootMilliseconds);
  values.insert("sampleCostMicroseconds", cost.nsecsElapsed() / 1000);
  d->previous = current; d->previousTime = bootMilliseconds;
  return values;
}
}

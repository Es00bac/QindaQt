// SPDX-License-Identifier: LGPL-3.0-or-later
#include "linux_telemetry_p.h"
#include <QDir>
#include <QFile>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <limits>
namespace QindaQt::Platform::Telemetry {
QByteArray readBounded(const QString &path, qint64 limit) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  const auto bytes = file.read(limit + 1);
  return bytes.size() <= limit ? bytes : QByteArray{};
}
std::optional<quint64> readUnsigned(const QString &path) {
  bool ok = false;
  const auto value = readBounded(path, 128).trimmed().toULongLong(&ok);
  return ok ? std::optional(value) : std::nullopt;
}
namespace {
QList<QByteArray> words(const QByteArray &line) { return line.simplified().split(' '); }
std::optional<quint64> integer(const QList<QByteArray> &parts, qsizetype index) {
  if (index >= parts.size()) return {};
  bool ok = false; const auto n = parts[index].toULongLong(&ok);
  return ok ? std::optional(n) : std::nullopt;
}
}
CounterSample readProc(const ReaderRoots &roots, QVariantMap *values) {
  CounterSample result;
  for (const auto &line : readBounded(roots.proc + "/stat", 1024 * 1024).split('\n')) {
    const auto parts = words(line);
    if (parts.size() < 5 || !parts[0].startsWith("cpu")) continue;
    CpuCounter counter; bool valid = true;
    for (qsizetype i = 1; i < std::min<qsizetype>(parts.size(), 9); ++i) {
      const auto n = integer(parts, i);
      if (!n || *n > std::numeric_limits<quint64>::max() - counter.total) { valid = false; break; }
      counter.total += *n;
      if (i == 4 || i == 5) counter.idle += *n;
    }
    if (valid && result.cpus.size() < 4096)
      result.cpus.insert(QString::fromLatin1(parts[0]), counter);
  }
  QMap<QByteArray, quint64> memory;
  for (const auto &line : readBounded(roots.proc + "/meminfo").split('\n')) {
    const auto parts = words(line);
    if (parts.size() < 3 || parts[2] != "kB") continue;
    const auto n = integer(parts, 1);
    if (n && *n <= std::numeric_limits<quint64>::max() / 1024) memory.insert(parts[0], *n * 1024);
  }
  for (const auto &[source, key] : {std::pair{"MemTotal:", "memoryTotalBytes"},
       {"MemAvailable:", "memoryAvailableBytes"}, {"SwapTotal:", "swapTotalBytes"},
       {"SwapFree:", "swapFreeBytes"}}) {
    if (memory.contains(source)) values->insert(key, QVariant::fromValue(memory.value(source)));
  }
  if (memory.contains("MemTotal:") && memory.contains("MemAvailable:") &&
      memory.value("MemTotal:") >= memory.value("MemAvailable:"))
    values->insert("memoryUsedBytes", QVariant::fromValue(memory.value("MemTotal:") - memory.value("MemAvailable:")));
  const auto load = words(readBounded(roots.proc + "/loadavg", 512));
  for (int i = 0; i < 3 && i < load.size(); ++i) {
    bool ok = false; const auto n = load[i].toDouble(&ok);
    if (ok && std::isfinite(n) && n >= 0) values->insert(QStringList{"load1", "load5", "load15"}[i], n);
  }
  const auto uptime = words(readBounded(roots.proc + "/uptime", 512));
  if (!uptime.isEmpty()) {
    bool ok = false; const auto n = uptime[0].toDouble(&ok);
    if (ok && std::isfinite(n) && n >= 0) values->insert("uptimeSeconds", n);
  }
  // Use one actual default-route interface, never sum bridge/VPN/physical
  // counters and count the same traffic multiple times. Addresses are ignored.
  quint64 bestMetric = std::numeric_limits<quint64>::max();
  for (const auto &line : readBounded(roots.proc + "/net/route").split('\n')) {
    const auto parts = words(line);
    if (parts.size() < 8 || parts[1] != "00000000") continue;
    bool ok = false; const auto flags = parts[3].toUInt(&ok, 16);
    const auto metric = integer(parts, 6);
    if (ok && (flags & 1U) && metric && *metric < bestMetric) {
      result.defaultInterface = QString::fromLatin1(parts[0]); bestMetric = *metric;
    }
  }
  for (const auto &line : readBounded(roots.proc + "/net/dev").split('\n')) {
    const auto colon = line.indexOf(':');
    if (colon < 1) continue;
    const auto name = QString::fromLatin1(line.left(colon).trimmed());
    const auto parts = words(line.mid(colon + 1));
    const auto rx = integer(parts, 0), tx = integer(parts, 8);
    if (name != "lo" && rx && tx && result.interfaces.size() < 128)
      result.interfaces.insert(name, {*rx, *tx});
  }
  if (result.defaultInterface.isEmpty() && !result.interfaces.isEmpty())
    result.defaultInterface = result.interfaces.firstKey();
  values->insert("networkInterface", result.defaultInterface);
  const auto disks = QDir(roots.sys + "/block").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
  QSet<QString> physical;
  for (const auto &disk : disks)
    if (QFile::exists(roots.sys + "/block/" + disk + "/device")) physical.insert(disk);
  for (const auto &line : readBounded(roots.proc + "/diskstats", 1024 * 1024).split('\n')) {
    const auto parts = words(line);
    if (parts.size() < 10 || !physical.contains(QString::fromLatin1(parts[2]))) continue;
    const auto rd = integer(parts, 5), wr = integer(parts, 9);
    if (rd && wr && *rd <= std::numeric_limits<quint64>::max() / 512 &&
        *wr <= std::numeric_limits<quint64>::max() / 512)
      result.disks.insert(QString::fromLatin1(parts[2]), {*rd * 512, *wr * 512});
  }
  return result;
}
}

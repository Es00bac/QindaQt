// SPDX-License-Identifier: GPL-3.0-or-later
#include "history_store.h"

#include <QDateTime>
#include <QVariantList>

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor {

namespace {

// A null/invalid/NaN reading is a gap, never a zero (wiki: unavailable
// readings show a dash).
double number(const QVariant &value) {
  if (!value.isValid() || value.isNull()) {
    return RingSeries::kMissing;
  }
  bool ok = false;
  const double parsed = value.toDouble(&ok);
  return ok && std::isfinite(parsed) ? parsed : RingSeries::kMissing;
}

double percentOf(double part, double total) {
  return total > 0.0 && !std::isnan(part) ? 100.0 * part / total
                                          : RingSeries::kMissing;
}

// Sums the known entries of one field; NaN when none are known, so an
// idle-but-unmeasured machine does not read as "0 B/s".
double sumField(const QVariantList &rows, const char *field) {
  double sum = 0.0;
  bool any = false;
  for (const QVariant &row : rows) {
    const double v = number(row.toMap().value(QLatin1String(field)));
    if (!std::isnan(v)) {
      sum += v;
      any = true;
    }
  }
  return any ? sum : RingSeries::kMissing;
}

} // namespace

HistoryStore::HistoryStore(int capacity, QObject *parent)
    : QObject(parent), m_capacity(capacity) {}

RingSeries &HistoryStore::series(const QString &channel) {
  auto it = m_series.find(channel);
  if (it == m_series.end()) {
    it = m_series.insert(channel, RingSeries(m_capacity));
  }
  return it.value();
}

bool HistoryStore::append(const QString &channel, qint64 timestampMs,
                          double value) {
  const bool stored = series(channel).push(timestampMs, value);
  if (stored) {
    m_latestMs = std::max(m_latestMs, timestampMs);
  }
  return stored;
}

QVector<double> HistoryStore::resample(const QString &channel, qint64 windowMs,
                                       int columns,
                                       RingSeries::Aggregate mode) const {
  const auto it = m_series.constFind(channel);
  if (it == m_series.constEnd()) {
    return QVector<double>(std::max(0, columns), RingSeries::kMissing);
  }
  const RingSeries &s = it.value();
  qint64 hold = 0;
  if (s.size() >= 2) {
    hold = (s.timestampAt(s.size() - 1) - s.timestampAt(s.size() - 2)) * 5 / 2;
  }
  return s.resample(m_latestMs, windowMs, columns, mode, hold);
}

bool HistoryStore::has(const QString &channel) const {
  return m_series.contains(channel);
}

int HistoryStore::count(const QString &channel) const {
  const auto it = m_series.constFind(channel);
  return it == m_series.constEnd() ? 0 : it->size();
}

double HistoryStore::last(const QString &channel) const {
  const auto it = m_series.constFind(channel);
  return it == m_series.constEnd() ? RingSeries::kMissing : it->last();
}

double HistoryStore::peak(const QString &channel, int windowSeconds) const {
  const QVector<double> cells =
      resample(channel, qint64(windowSeconds) * 1000, 64, RingSeries::Aggregate::Max);
  double best = RingSeries::kMissing;
  for (double v : cells) {
    if (!std::isnan(v) && (std::isnan(best) || v > best)) {
      best = v;
    }
  }
  return best;
}

void HistoryStore::bump(qint64 timestampMs) {
  m_latestMs = std::max(m_latestMs, timestampMs);
  ++m_revision;
  Q_EMIT updated();
}

void HistoryStore::ingestSnapshot(const QVariantMap &snapshot) {
  qint64 now = snapshot.value(QStringLiteral("timestamp")).toLongLong();
  if (now <= 0) {
    now = QDateTime::currentMSecsSinceEpoch();
  }

  if (!m_seeded) {
    m_seeded = true;
    const QVariantList history = snapshot.value(QStringLiteral("history")).toList();
    for (const QVariant &entry : history) {
      const QVariantMap row = entry.toMap();
      const qint64 t = row.value(QStringLiteral("timestamp")).toLongLong();
      if (t <= 0) {
        continue;
      }
      append(QStringLiteral("cpu"), t, number(row.value(QStringLiteral("cpu"))));
      append(QStringLiteral("mem.used"), t,
             number(row.value(QStringLiteral("memory"))));
      append(QStringLiteral("net.rx"), t, number(row.value(QStringLiteral("netRx"))));
      append(QStringLiteral("net.tx"), t, number(row.value(QStringLiteral("netTx"))));
      append(QStringLiteral("disk.read"), t,
             number(row.value(QStringLiteral("diskRead"))));
      append(QStringLiteral("disk.write"), t,
             number(row.value(QStringLiteral("diskWrite"))));
    }
  }

  append(QStringLiteral("cpu"), now, number(snapshot.value(QStringLiteral("cpu"))));
  for (const QVariant &core : snapshot.value(QStringLiteral("cores")).toList()) {
    const QVariantMap row = core.toMap();
    append(QStringLiteral("core.") + row.value(QStringLiteral("id")).toString(),
           now, number(row.value(QStringLiteral("usage"))));
  }

  const QVariantMap memory = snapshot.value(QStringLiteral("memory")).toMap();
  const double total = number(memory.value(QStringLiteral("total")));
  const double used = number(memory.value(QStringLiteral("used")));
  const double cached = number(memory.value(QStringLiteral("cached")));
  append(QStringLiteral("mem.used"), now, percentOf(used, total));
  append(QStringLiteral("mem.cached"), now, percentOf(cached, total));
  append(QStringLiteral("mem.app"), now,
         percentOf(std::isnan(cached) ? used : std::max(0.0, used - cached), total));
  append(QStringLiteral("swap"), now,
         percentOf(number(memory.value(QStringLiteral("swapUsed"))),
                   number(memory.value(QStringLiteral("swapTotal")))));

  const QVariantList network = snapshot.value(QStringLiteral("network")).toList();
  for (const QVariant &iface : network) {
    const QVariantMap row = iface.toMap();
    const QString name = row.value(QStringLiteral("name")).toString();
    append(QStringLiteral("net.") + name + QStringLiteral(".rx"), now,
           number(row.value(QStringLiteral("rxRate"))));
    append(QStringLiteral("net.") + name + QStringLiteral(".tx"), now,
           number(row.value(QStringLiteral("txRate"))));
  }
  // The history entries carry an aggregate that already excludes nothing, so
  // keep the live aggregate on the same definition rather than excluding lo.
  append(QStringLiteral("net.rx"), now, sumField(network, "rxRate"));
  append(QStringLiteral("net.tx"), now, sumField(network, "txRate"));

  const QVariantList disks = snapshot.value(QStringLiteral("disks")).toList();
  append(QStringLiteral("disk.read"), now, sumField(disks, "readRate"));
  append(QStringLiteral("disk.write"), now, sumField(disks, "writeRate"));

  bump(now);
}

void HistoryStore::ingestHardware(const QVariantMap &hardware,
                                  qint64 timestampMs) {
  if (timestampMs <= 0) {
    timestampMs = QDateTime::currentMSecsSinceEpoch();
  }
  for (const QVariant &entry : hardware.value(QStringLiteral("sensors")).toList()) {
    const QVariantMap sensor = entry.toMap();
    append(QStringLiteral("sensor:") + sensor.value(QStringLiteral("id")).toString(),
           timestampMs, number(sensor.value(QStringLiteral("value"))));
  }
  for (const QVariant &entry : hardware.value(QStringLiteral("gpus")).toList()) {
    const QVariantMap gpu = entry.toMap();
    const QString prefix = QStringLiteral("gpu.") + gpu.value(QStringLiteral("id")).toString();
    append(prefix + QStringLiteral(".busy"), timestampMs,
           number(gpu.value(QStringLiteral("busy"))));
    append(prefix + QStringLiteral(".power"), timestampMs,
           number(gpu.value(QStringLiteral("power"))));
    append(prefix + QStringLiteral(".temp"), timestampMs,
           number(gpu.value(QStringLiteral("temperature"))));
    append(prefix + QStringLiteral(".vram"), timestampMs,
           percentOf(number(gpu.value(QStringLiteral("memoryUsed"))),
                     number(gpu.value(QStringLiteral("memoryTotal")))));
  }
  bump(timestampMs);
}

} // namespace QindaQt::SystemMonitor

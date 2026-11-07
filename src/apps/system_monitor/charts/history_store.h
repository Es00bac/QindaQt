// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ring_series.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantMap>

namespace QindaQt::SystemMonitor {

/**
 * Named time-series channels, held in C++ ring buffers.
 *
 * This is the only history the charts read; QML never keeps sample arrays.
 * Producers (main.cpp wires MonitorEngine::updated and the facade's hardware
 * signal) call ingestSnapshot() / ingestHardware(); consumers (ChartItem,
 * HeatmapItem, legends) resample by channel name.
 *
 * Channel names (AGENT-CONTRACT with the qml/panels files and charts/chart_item):
 *   cpu, core.<n>                      percent, 0..100
 *   mem.used, mem.app, mem.cached      percent of total memory; mem.app is
 *                                      used minus cached so mem.app+mem.cached
 *                                      stacks to mem.used
 *   swap                               percent of swap
 *   net.rx, net.tx                     bytes/s summed over interfaces
 *   net.<iface>.rx, net.<iface>.tx     bytes/s
 *   disk.read, disk.write              bytes/s summed over devices
 *   gpu.<id>.busy|power|temp|vram      percent / W / degC / percent
 *   sensor:<sensor id>                 raw hwmon value in its native unit
 *
 * Threading: GUI thread only. Time is the newest ingested sample, not the
 * wall clock, so paused charts freeze instead of scrolling empty.
 */
class HistoryStore final : public QObject {
  Q_OBJECT
  Q_PROPERTY(int revision READ revision NOTIFY updated)

public:
  explicit HistoryStore(int capacity = 2048, QObject *parent = nullptr);

  [[nodiscard]] int revision() const { return m_revision; }
  [[nodiscard]] qint64 latestMs() const { return m_latestMs; }
  [[nodiscard]] int channelCount() const { return int(m_series.size()); }

  /// Returns false when the sample was rejected as not newer.
  bool append(const QString &channel, qint64 timestampMs, double value);

  /// Resamples a channel over the trailing `windowMs` ending at latestMs().
  /// Unknown channels return all-NaN columns.
  [[nodiscard]] QVector<double>
  resample(const QString &channel, qint64 windowMs, int columns,
           RingSeries::Aggregate mode = RingSeries::Aggregate::Mean) const;

  Q_INVOKABLE [[nodiscard]] bool has(const QString &channel) const;
  Q_INVOKABLE [[nodiscard]] int count(const QString &channel) const;
  /// Newest value or NaN (QML sees NaN; Facade.known() filters it).
  Q_INVOKABLE [[nodiscard]] double last(const QString &channel) const;
  /// Largest value in the window, NaN when none. For legends and labels.
  Q_INVOKABLE [[nodiscard]] double peak(const QString &channel,
                                        int windowSeconds) const;

  /// Absorbs one MonitorEngine snapshot (see its published contract). The
  /// first call also seeds cpu/mem/net/disk from `history` so a new panel or
  /// detached window shows past minutes immediately.
  void ingestSnapshot(const QVariantMap &snapshot);
  /// Absorbs one HardwareSampler result: sensors and GPUs.
  void ingestHardware(const QVariantMap &hardware, qint64 timestampMs);

Q_SIGNALS:
  void updated();

private:
  RingSeries &series(const QString &channel);
  void bump(qint64 timestampMs);

  QHash<QString, RingSeries> m_series;
  int m_capacity;
  int m_revision = 0;
  qint64 m_latestMs = 0;
  bool m_seeded = false; // history seeding happens once, on the first snapshot
};

} // namespace QindaQt::SystemMonitor

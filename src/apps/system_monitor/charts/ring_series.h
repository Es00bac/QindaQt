// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtGlobal>
#include <QVector>

#include <limits>

namespace QindaQt::SystemMonitor {

/**
 * Fixed-capacity time series: the oldest sample is overwritten when full.
 *
 * Samples carry their own timestamps because the monitor feeds series at
 * different cadences (procfs at the process interval, hwmon on its slower
 * hardware cadence). Charts therefore ask for a time window resampled onto a
 * column count instead of indexing samples, and two series with different
 * cadences line up on the same axis.
 *
 * Thread affinity: none; not synchronized. Owned and used on the GUI thread
 * by HistoryStore. A missing reading is pushed as NaN and stays NaN through
 * resampling (a gap), never a zero.
 */
class RingSeries final {
public:
  enum class Aggregate { Mean, Max };

  explicit RingSeries(int capacity = 2048);

  [[nodiscard]] int capacity() const { return m_capacity; }
  [[nodiscard]] int size() const { return m_size; }
  [[nodiscard]] bool empty() const { return m_size == 0; }

  /// Appends a sample. Returns false and stores nothing when `timestampMs` is
  /// not strictly after the newest stored timestamp (a duplicate tick or a
  /// clock step backwards must not corrupt ordering).
  bool push(qint64 timestampMs, double value);

  /// Index 0 is the oldest retained sample.
  [[nodiscard]] qint64 timestampAt(int index) const;
  [[nodiscard]] double valueAt(int index) const;
  [[nodiscard]] qint64 newestTimestamp() const;
  /// Newest value, or NaN when empty.
  [[nodiscard]] double last() const;

  /**
   * Resamples (endMs - windowMs, endMs] onto `columns` equal buckets,
   * oldest first. A bucket with no sample is NaN, except that a series
   * sampled slower than a bucket carries the previous bucket's value forward
   * for up to `holdMs` so a 2 s sensor does not look like a dotted line on a
   * 30 s window. Mean aggregation averages the known samples in a bucket;
   * Max keeps the peak so a spike survives downsampling.
   */
  [[nodiscard]] QVector<double> resample(qint64 endMs, qint64 windowMs,
                                         int columns, Aggregate mode,
                                         qint64 holdMs = 0) const;

  static constexpr double kMissing = std::numeric_limits<double>::quiet_NaN();

private:
  [[nodiscard]] int physical(int logical) const;

  QVector<qint64> m_times;
  QVector<double> m_values;
  int m_capacity;
  int m_head = 0; // physical index of the oldest sample
  int m_size = 0;
};

} // namespace QindaQt::SystemMonitor

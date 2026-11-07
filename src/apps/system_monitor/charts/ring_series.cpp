// SPDX-License-Identifier: GPL-3.0-or-later
#include "ring_series.h"

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor {

RingSeries::RingSeries(int capacity)
    : m_times(std::max(2, capacity)), m_values(std::max(2, capacity)),
      m_capacity(std::max(2, capacity)) {}

int RingSeries::physical(int logical) const {
  return (m_head + logical) % m_capacity;
}

bool RingSeries::push(qint64 timestampMs, double value) {
  if (m_size > 0 && timestampMs <= newestTimestamp()) {
    return false;
  }
  if (m_size == m_capacity) {
    m_times[m_head] = timestampMs;
    m_values[m_head] = value;
    m_head = (m_head + 1) % m_capacity;
    return true;
  }
  const int slot = physical(m_size);
  m_times[slot] = timestampMs;
  m_values[slot] = value;
  ++m_size;
  return true;
}

qint64 RingSeries::timestampAt(int index) const {
  return index < 0 || index >= m_size ? 0 : m_times[physical(index)];
}

double RingSeries::valueAt(int index) const {
  return index < 0 || index >= m_size ? kMissing : m_values[physical(index)];
}

qint64 RingSeries::newestTimestamp() const {
  return m_size == 0 ? 0 : m_times[physical(m_size - 1)];
}

double RingSeries::last() const { return valueAt(m_size - 1); }

QVector<double> RingSeries::resample(qint64 endMs, qint64 windowMs, int columns,
                                     Aggregate mode, qint64 holdMs) const {
  QVector<double> out(std::max(0, columns), kMissing);
  if (columns <= 0 || windowMs <= 0 || m_size == 0) {
    return out;
  }
  const qint64 startMs = endMs - windowMs;
  QVector<double> sum(columns, 0.0);
  QVector<int> count(columns, 0);
  QVector<qint64> newest(columns, 0);
  // Walk newest to oldest and stop at the window start: a 15 minute window
  // over a 2048 sample ring touches only the samples it needs.
  for (int i = m_size - 1; i >= 0; --i) {
    const qint64 t = m_times[physical(i)];
    if (t <= startMs) {
      break;
    }
    if (t > endMs) {
      continue;
    }
    const double v = m_values[physical(i)];
    if (std::isnan(v)) {
      continue;
    }
    const int column = std::min<int>(
        columns - 1, int(((t - startMs - 1) * columns) / windowMs));
    if (mode == Aggregate::Max) {
      sum[column] = count[column] == 0 ? v : std::max(sum[column], v);
    } else {
      sum[column] += v;
    }
    ++count[column];
    newest[column] = std::max(newest[column], t);
  }
  const qint64 bucketMs = std::max<qint64>(1, windowMs / columns);
  double carried = kMissing;
  qint64 carriedAt = 0;
  for (int c = 0; c < columns; ++c) {
    if (count[c] > 0) {
      out[c] = mode == Aggregate::Max ? sum[c] : sum[c] / count[c];
      carried = out[c];
      carriedAt = newest[c];
    } else if (holdMs > 0 && !std::isnan(carried)
               && (startMs + (c + 1) * bucketMs) - carriedAt <= holdMs) {
      out[c] = carried;
    }
  }
  return out;
}

} // namespace QindaQt::SystemMonitor

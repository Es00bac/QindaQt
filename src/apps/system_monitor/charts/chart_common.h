// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QList>
#include <QRgb>
#include <QVariantList>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor::ChartCommon {

/// How many time columns a chart of this logical width resamples to. About
/// one column per 3 logical pixels keeps a 15 minute window readable at 4K
/// without per-pixel work, and is clamped so a tiny item still draws.
inline int columnsFor(qreal width) {
  return std::clamp(int(width / 3.0), 8, 480);
}

inline QList<QColor> colorsFrom(const QVariantList &list) {
  QList<QColor> out;
  out.reserve(list.size());
  for (const QVariant &v : list) {
    out.append(v.value<QColor>());
  }
  return out;
}

/// 256-entry lookup from a low-to-high colour list; empty when the list is.
inline QVector<QRgb> buildLut(const QList<QColor> &stops) {
  QVector<QRgb> lut;
  if (stops.isEmpty()) {
    return lut;
  }
  lut.resize(256);
  for (int i = 0; i < 256; ++i) {
    if (stops.size() == 1) {
      lut[i] = stops.first().rgba();
      continue;
    }
    const double pos = double(i) / 255.0 * double(stops.size() - 1);
    const int lo = std::min(int(pos), int(stops.size()) - 2);
    const double f = pos - lo;
    const QColor a = stops[lo];
    const QColor b = stops[lo + 1];
    lut[i] = qRgba(int(a.red() + (b.red() - a.red()) * f),
                   int(a.green() + (b.green() - a.green()) * f),
                   int(a.blue() + (b.blue() - a.blue()) * f),
                   int(a.alpha() + (b.alpha() - a.alpha()) * f));
  }
  return lut;
}

/// Three-sided moving average that ignores gaps; a gap stays a gap.
inline QVector<double> smoothed(const QVector<double> &in) {
  QVector<double> out = in;
  for (int i = 0; i < in.size(); ++i) {
    if (std::isnan(in[i])) {
      continue;
    }
    double sum = 0.0;
    int n = 0;
    for (int k = std::max(0, i - 2); k <= std::min<int>(int(in.size()) - 1, i + 2); ++k) {
      if (!std::isnan(in[k])) {
        sum += in[k];
        ++n;
      }
    }
    out[i] = sum / n;
  }
  return out;
}

} // namespace QindaQt::SystemMonitor::ChartCommon

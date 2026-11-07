// SPDX-License-Identifier: GPL-3.0-or-later
#include "chart_item.h"

#include "chart_common.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor {

namespace {

constexpr double kHeadroom = 1.15;

// One run of consecutive known columns: the unit every style draws, so a gap
// (NaN) breaks the shape instead of being interpolated across.
struct Run final {
  int first = 0;
  int last = 0; // inclusive
};

QList<Run> runsOf(const QVector<double> &v) {
  QList<Run> runs;
  int start = -1;
  for (int i = 0; i <= v.size(); ++i) {
    const bool known = i < v.size() && !std::isnan(v[i]);
    if (known && start < 0) {
      start = i;
    } else if (!known && start >= 0) {
      runs.append({start, i - 1});
      start = -1;
    }
  }
  return runs;
}

} // namespace

ChartItem::ChartItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
  setAntialiasing(true);
  setOpaquePainting(false);
}

void ChartItem::setStore(HistoryStore *store) {
  if (m_store == store) {
    return;
  }
  if (m_store != nullptr) {
    disconnect(m_store, nullptr, this, nullptr);
  }
  m_store = store;
  if (m_store != nullptr) {
    connect(m_store, &HistoryStore::updated, this, &ChartItem::rebuild);
  }
  Q_EMIT storeChanged();
  rebuild();
}

#define QSM_SET(Type, member, name)                                            \
  void ChartItem::name(Type value) {                                           \
    if (member == value) {                                                     \
      return;                                                                  \
    }                                                                          \
    member = value;                                                            \
    Q_EMIT optionsChanged();                                                   \
    rebuild();                                                                 \
  }
QSM_SET(const QStringList &, m_channels, setChannels)
QSM_SET(const QString &, m_style, setStyle)
QSM_SET(int, m_windowSeconds, setWindowSeconds)
QSM_SET(bool, m_grid, setGrid)
QSM_SET(const QString &, m_scale, setScale)
QSM_SET(bool, m_smooth, setSmooth)
QSM_SET(qreal, m_fixedMax, setFixedMax)
QSM_SET(qreal, m_autoFloor, setAutoFloor)
QSM_SET(const QColor &, m_gridColor, setGridColor)
QSM_SET(const QColor &, m_baselineColor, setBaselineColor)
QSM_SET(qreal, m_lineWidth, setLineWidth)
#undef QSM_SET

void ChartItem::setColors(const QVariantList &colors) {
  if (m_colorList == colors) {
    return;
  }
  m_colorList = colors;
  m_colors = ChartCommon::colorsFrom(colors);
  Q_EMIT optionsChanged();
  update();
}

void ChartItem::setGradient(const QVariantList &colors) {
  if (m_gradientList == colors) {
    return;
  }
  m_gradientList = colors;
  m_gradient = ChartCommon::colorsFrom(colors);
  Q_EMIT optionsChanged();
  update();
}

void ChartItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
  QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
  if (newGeometry.width() != oldGeometry.width()) {
    rebuild(); // the column count follows the width
  } else {
    update();
  }
}

QColor ChartItem::seriesColor(int index) const {
  if (m_colors.isEmpty()) {
    return QColor(90, 160, 240);
  }
  return m_colors[index % m_colors.size()];
}

double ChartItem::normalize(double value) const {
  if (m_scaleMax <= 0.0 || std::isnan(value)) {
    return 0.0;
  }
  const double n = m_scale == QLatin1String("log")
                       ? std::log10(1.0 + std::max(0.0, value)) / std::log10(1.0 + m_scaleMax)
                       : value / m_scaleMax;
  return std::clamp(n, 0.0, 1.0);
}

void ChartItem::rebuild() {
  m_data.clear();
  const int columns = ChartCommon::columnsFor(width());
  bool any = false;
  if (m_store != nullptr) {
    for (const QString &channel : std::as_const(m_channels)) {
      QVector<double> cells = m_store->resample(
          channel, qint64(m_windowSeconds) * 1000, columns,
          m_style == QLatin1String("bars") ? RingSeries::Aggregate::Max
                                           : RingSeries::Aggregate::Mean);
      if (m_smooth && m_style != QLatin1String("bars")) {
        cells = ChartCommon::smoothed(cells);
      }
      for (double v : std::as_const(cells)) {
        any = any || !std::isnan(v);
      }
      m_data.append(cells);
    }
  }

  // Scale: fixed pins the top; auto and log fit the visible peak. Stacked
  // charts fit the column sums, because that is the height that is drawn.
  qreal top = m_fixedMax;
  if (m_scale != QLatin1String("fixed") || m_fixedMax <= 0.0) {
    double peak = 0.0;
    for (int c = 0; c < columns; ++c) {
      double sum = 0.0;
      for (const QVector<double> &series : std::as_const(m_data)) {
        const double v = c < series.size() ? series[c] : std::nan("");
        if (std::isnan(v)) {
          continue;
        }
        if (m_style == QLatin1String("stacked")) {
          sum += v;
        } else {
          peak = std::max(peak, v);
        }
      }
      peak = std::max(peak, sum);
    }
    top = std::max<qreal>(m_autoFloor, peak * kHeadroom);
    if (top <= 0.0) {
      top = std::max<qreal>(1.0, m_autoFloor);
    }
  }
  if (!qFuzzyCompare(1.0 + top, 1.0 + m_scaleMax) || any != m_hasData) {
    m_scaleMax = top;
    m_hasData = any;
    Q_EMIT scaleMaxChanged();
  }
  update();
}

void ChartItem::paint(QPainter *painter) {
  const qreal w = width();
  const qreal h = height();
  if (w < 2.0 || h < 2.0) {
    return;
  }
  painter->setRenderHint(QPainter::Antialiasing, true);
  const bool mirrored = m_style == QLatin1String("mirrored");
  const bool stacked = m_style == QLatin1String("stacked");
  const bool bars = m_style == QLatin1String("bars");
  const bool step = m_style == QLatin1String("step");
  const bool filled = m_style != QLatin1String("line") && !step;
  const qreal base = mirrored ? h / 2.0 : h;
  const qreal span = mirrored ? h / 2.0 : h;

  if (m_grid) {
    painter->setPen(QPen(m_gridColor, 1));
    const int rows = mirrored ? 2 : 4;
    for (int i = 1; i < rows; ++i) {
      const qreal y = std::round(h * i / rows) + 0.5;
      painter->drawLine(QPointF(0, y), QPointF(w, y));
    }
    for (int i = 1; i < 4; ++i) {
      const qreal x = std::round(w * i / 4.0) + 0.5;
      painter->drawLine(QPointF(x, 0), QPointF(x, h));
    }
  }
  painter->setPen(QPen(m_baselineColor, 1));
  painter->drawLine(QPointF(0, std::round(base) - 0.5), QPointF(w, std::round(base) - 0.5));

  const int channelCount = int(m_data.size());
  if (channelCount == 0) {
    ++m_paintCount;
    Q_EMIT painted();
    return;
  }
  const int columns = int(m_data.first().size());
  const qreal dx = columns > 1 ? w / (columns - 1) : w;

  // Cumulative heights for stacked charts: lower[i] .. upper[i] is band i.
  QVector<QVector<double>> upper(channelCount, QVector<double>(columns, std::nan("")));
  QVector<QVector<double>> lower(channelCount, QVector<double>(columns, 0.0));
  for (int c = 0; c < columns; ++c) {
    double running = 0.0;
    for (int s = 0; s < channelCount; ++s) {
      const double v = m_data[s][c];
      if (std::isnan(v)) {
        continue;
      }
      lower[s][c] = stacked ? running : 0.0;
      running = stacked ? running + v : 0.0;
      upper[s][c] = stacked ? running : v;
    }
  }

  // Draw back to front so the first channel stays visible on top of an
  // overlaid second one; stacked bands do not overlap, order is irrelevant.
  for (int s = channelCount - 1; s >= 0; --s) {
    const QColor color = seriesColor(s);
    const bool down = mirrored && s == 1;
    const auto yOf = [&](double v) {
      const double n = normalize(v);
      return down ? base + n * span : base - n * span;
    };
    QBrush brush(QColor(color.red(), color.green(), color.blue(), 110));
    QPen pen(color, m_lineWidth);
    pen.setJoinStyle(Qt::RoundJoin);
    if (s == 0 && !m_gradient.isEmpty() && !stacked && !mirrored) {
      QLinearGradient g(0, h, 0, 0);
      QLinearGradient fill(0, h, 0, 0);
      for (int i = 0; i < m_gradient.size(); ++i) {
        const qreal at = m_gradient.size() == 1 ? 0.0
                                                 : qreal(i) / qreal(m_gradient.size() - 1);
        QColor line = m_gradient[i];
        QColor area = line;
        area.setAlpha(120);
        g.setColorAt(at, line);
        fill.setColorAt(at, area);
      }
      brush = QBrush(fill);
      pen = QPen(QBrush(g), m_lineWidth);
    }

    for (const Run &run : runsOf(m_data[s])) {
      if (bars) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(brush);
        const qreal bw = std::max<qreal>(1.0, w / columns - 1.0);
        for (int c = run.first; c <= run.last; ++c) {
          const qreal y = yOf(upper[s][c]);
          painter->drawRect(QRectF(c * (w / columns), std::min(y, base), bw,
                                   std::max<qreal>(1.0, std::abs(base - y))));
        }
        continue;
      }
      QPainterPath edge;
      for (int c = run.first; c <= run.last; ++c) {
        const QPointF p(c * dx, yOf(upper[s][c]));
        if (c == run.first) {
          edge.moveTo(p);
        } else if (step) {
          edge.lineTo(QPointF(p.x(), yOf(upper[s][c - 1])));
          edge.lineTo(p);
        } else {
          edge.lineTo(p);
        }
      }
      if (filled) {
        QPainterPath area = edge;
        for (int c = run.last; c >= run.first; --c) {
          area.lineTo(QPointF(c * dx, stacked ? yOf(lower[s][c]) : base));
        }
        area.closeSubpath();
        painter->setPen(Qt::NoPen);
        painter->setBrush(brush);
        painter->drawPath(area);
      }
      painter->setBrush(Qt::NoBrush);
      painter->setPen(pen);
      painter->drawPath(edge);
    }
  }
  ++m_paintCount;
  Q_EMIT painted();
}

} // namespace QindaQt::SystemMonitor

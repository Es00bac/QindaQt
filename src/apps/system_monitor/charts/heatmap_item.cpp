// SPDX-License-Identifier: GPL-3.0-or-later
#include "heatmap_item.h"

#include "chart_common.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor {

HeatmapItem::HeatmapItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
  setOpaquePainting(false);
}

void HeatmapItem::setStore(HistoryStore *store) {
  if (m_store == store) {
    return;
  }
  if (m_store != nullptr) {
    disconnect(m_store, nullptr, this, nullptr);
  }
  m_store = store;
  if (m_store != nullptr) {
    connect(m_store, &HistoryStore::updated, this, &HeatmapItem::rebuild);
  }
  Q_EMIT changed();
  rebuild();
}

void HeatmapItem::setChannels(const QStringList &channels) {
  if (m_channels == channels) {
    return;
  }
  m_channels = channels;
  Q_EMIT changed();
  rebuild();
}

void HeatmapItem::setGradient(const QVariantList &colors) {
  if (m_gradientList == colors) {
    return;
  }
  m_gradientList = colors;
  m_lut = ChartCommon::buildLut(ChartCommon::colorsFrom(colors));
  Q_EMIT changed();
  rebuild();
}

void HeatmapItem::setWindowSeconds(int seconds) {
  if (m_windowSeconds == seconds) {
    return;
  }
  m_windowSeconds = seconds;
  Q_EMIT changed();
  rebuild();
}

void HeatmapItem::setMinValue(qreal value) {
  if (m_min != value) {
    m_min = value;
    Q_EMIT changed();
    rebuild();
  }
}

void HeatmapItem::setMaxValue(qreal value) {
  if (m_max != value) {
    m_max = value;
    Q_EMIT changed();
    rebuild();
  }
}

void HeatmapItem::setEmptyColor(const QColor &color) {
  if (m_empty != color) {
    m_empty = color;
    Q_EMIT changed();
    rebuild();
  }
}

void HeatmapItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
  QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
  if (newGeometry.width() != oldGeometry.width()) {
    rebuild();
  } else {
    update();
  }
}

void HeatmapItem::rebuild() {
  const int rows = int(m_channels.size());
  const int columns = ChartCommon::columnsFor(width());
  if (rows == 0 || m_store == nullptr) {
    m_image = QImage();
    update();
    return;
  }
  QImage image(columns, rows, QImage::Format_ARGB32_Premultiplied);
  image.fill(Qt::transparent);
  const double span = m_max > m_min ? m_max - m_min : 1.0;
  for (int r = 0; r < rows; ++r) {
    const QVector<double> cells = m_store->resample(
        m_channels[r], qint64(m_windowSeconds) * 1000, columns);
    auto *line = reinterpret_cast<QRgb *>(image.scanLine(r));
    for (int c = 0; c < columns; ++c) {
      if (std::isnan(cells[c]) || m_lut.isEmpty()) {
        line[c] = qPremultiply(m_empty.rgba());
        continue;
      }
      const double t = std::clamp((cells[c] - m_min) / span, 0.0, 1.0);
      line[c] = qPremultiply(m_lut[int(t * 255.0)]);
    }
  }
  m_image = image;
  update();
}

void HeatmapItem::paint(QPainter *painter) {
  if (!m_image.isNull() && width() >= 1.0 && height() >= 1.0) {
    // Nearest-neighbour on purpose: cells are data, not pixels to blend.
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(0, 0, width(), height()), m_image);
  }
  ++m_paintCount;
  Q_EMIT painted();
}

} // namespace QindaQt::SystemMonitor

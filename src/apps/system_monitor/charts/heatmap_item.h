// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "history_store.h"

#include <QColor>
#include <QImage>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QStringList>
#include <QVariantList>

namespace QindaQt::SystemMonitor {

/**
 * Channels by time as a heatmap: one row per channel (a CPU core), one
 * column per time bucket, colour from a low-to-high `gradient` over
 * `minValue`..`maxValue`. Used for the per-core CPU view. Gaps paint as
 * `emptyColor`, never as the lowest colour.
 *
 * The item renders a small QImage (rows x columns) and scales it up without
 * smoothing, so cost is proportional to cells, not pixels, at any resolution.
 */
class HeatmapItem : public QQuickPaintedItem {
  Q_OBJECT
  Q_PROPERTY(QindaQt::SystemMonitor::HistoryStore *store READ store WRITE setStore
                 NOTIFY changed)
  Q_PROPERTY(QStringList channels READ channels WRITE setChannels NOTIFY changed)
  Q_PROPERTY(QVariantList gradient READ gradient WRITE setGradient NOTIFY changed)
  Q_PROPERTY(int windowSeconds READ windowSeconds WRITE setWindowSeconds NOTIFY changed)
  Q_PROPERTY(qreal minValue READ minValue WRITE setMinValue NOTIFY changed)
  Q_PROPERTY(qreal maxValue READ maxValue WRITE setMaxValue NOTIFY changed)
  Q_PROPERTY(QColor emptyColor READ emptyColor WRITE setEmptyColor NOTIFY changed)
  Q_PROPERTY(int paintCount READ paintCount NOTIFY painted)

public:
  explicit HeatmapItem(QQuickItem *parent = nullptr);

  [[nodiscard]] HistoryStore *store() const { return m_store; }
  void setStore(HistoryStore *store);
  [[nodiscard]] QStringList channels() const { return m_channels; }
  void setChannels(const QStringList &channels);
  [[nodiscard]] QVariantList gradient() const { return m_gradientList; }
  void setGradient(const QVariantList &colors);
  [[nodiscard]] int windowSeconds() const { return m_windowSeconds; }
  void setWindowSeconds(int seconds);
  [[nodiscard]] qreal minValue() const { return m_min; }
  void setMinValue(qreal value);
  [[nodiscard]] qreal maxValue() const { return m_max; }
  void setMaxValue(qreal value);
  [[nodiscard]] QColor emptyColor() const { return m_empty; }
  void setEmptyColor(const QColor &color);
  [[nodiscard]] int paintCount() const { return m_paintCount; }

  void paint(QPainter *painter) override;

Q_SIGNALS:
  void changed();
  void painted();

protected:
  void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
  void rebuild();

  QPointer<HistoryStore> m_store;
  QStringList m_channels;
  QVariantList m_gradientList;
  QVector<QRgb> m_lut;
  int m_windowSeconds = 60;
  qreal m_min = 0.0;
  qreal m_max = 100.0;
  QColor m_empty{128, 128, 128, 40};
  QImage m_image;
  int m_paintCount = 0;
};

} // namespace QindaQt::SystemMonitor

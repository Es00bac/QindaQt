// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "history_store.h"

#include <QColor>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QStringList>
#include <QVariantList>

namespace QindaQt::SystemMonitor {

/**
 * The one time-series chart every graph in the monitor uses.
 *
 * Reads channels from a HistoryStore (never from QML arrays), resamples them
 * onto a column count derived from the item width, and paints one of the
 * styles: line, area, stacked, bars, step or mirrored. Legend, axis labels
 * and the settings popover are QML (qml/parts/Chart.qml); this item draws
 * only plot geometry so that those can use the toolkit's text and theme.
 *
 * Style semantics (AGENT-CONTRACT with DisplayPreferences, which validates
 * the same names): `stacked` sums channels in order and needs them to be
 * additive; `mirrored` draws channel 0 up and channel 1 down from a centre
 * baseline on one shared scale; `bars` overlays channels. Scale `fixed` pins
 * the top at `fixedMax`, `auto` fits the visible peak plus headroom (never
 * below `autoFloor`), `log` is auto on a log10(1+v) axis for rates.
 *
 * Performance: one repaint per store update, no per-sample scene items.
 * Ownership: does not own the store; a destroyed store clears the chart.
 */
class ChartItem : public QQuickPaintedItem {
  Q_OBJECT
  Q_PROPERTY(QindaQt::SystemMonitor::HistoryStore *store READ store WRITE setStore
                 NOTIFY storeChanged)
  Q_PROPERTY(QStringList channels READ channels WRITE setChannels NOTIFY optionsChanged)
  Q_PROPERTY(QVariantList colors READ colors WRITE setColors NOTIFY optionsChanged)
  Q_PROPERTY(QVariantList gradient READ gradient WRITE setGradient NOTIFY optionsChanged)
  Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY optionsChanged)
  Q_PROPERTY(int windowSeconds READ windowSeconds WRITE setWindowSeconds
                 NOTIFY optionsChanged)
  Q_PROPERTY(bool grid READ grid WRITE setGrid NOTIFY optionsChanged)
  Q_PROPERTY(QString scale READ scale WRITE setScale NOTIFY optionsChanged)
  Q_PROPERTY(bool smooth READ smooth WRITE setSmooth NOTIFY optionsChanged)
  Q_PROPERTY(qreal fixedMax READ fixedMax WRITE setFixedMax NOTIFY optionsChanged)
  Q_PROPERTY(qreal autoFloor READ autoFloor WRITE setAutoFloor NOTIFY optionsChanged)
  Q_PROPERTY(QColor gridColor READ gridColor WRITE setGridColor NOTIFY optionsChanged)
  Q_PROPERTY(QColor baselineColor READ baselineColor WRITE setBaselineColor
                 NOTIFY optionsChanged)
  Q_PROPERTY(qreal lineWidth READ lineWidth WRITE setLineWidth NOTIFY optionsChanged)
  Q_PROPERTY(qreal scaleMax READ scaleMax NOTIFY scaleMaxChanged)
  Q_PROPERTY(bool hasData READ hasData NOTIFY scaleMaxChanged)
  /// Counts completed paints; tests use it to prove a style actually drew.
  Q_PROPERTY(int paintCount READ paintCount NOTIFY painted)

public:
  explicit ChartItem(QQuickItem *parent = nullptr);

  [[nodiscard]] HistoryStore *store() const { return m_store; }
  void setStore(HistoryStore *store);
  [[nodiscard]] QStringList channels() const { return m_channels; }
  void setChannels(const QStringList &channels);
  [[nodiscard]] QVariantList colors() const { return m_colorList; }
  void setColors(const QVariantList &colors);
  [[nodiscard]] QVariantList gradient() const { return m_gradientList; }
  void setGradient(const QVariantList &colors);
  [[nodiscard]] QString style() const { return m_style; }
  void setStyle(const QString &style);
  [[nodiscard]] int windowSeconds() const { return m_windowSeconds; }
  void setWindowSeconds(int seconds);
  [[nodiscard]] bool grid() const { return m_grid; }
  void setGrid(bool grid);
  [[nodiscard]] QString scale() const { return m_scale; }
  void setScale(const QString &scale);
  [[nodiscard]] bool smooth() const { return m_smooth; }
  void setSmooth(bool smooth);
  [[nodiscard]] qreal fixedMax() const { return m_fixedMax; }
  void setFixedMax(qreal value);
  [[nodiscard]] qreal autoFloor() const { return m_autoFloor; }
  void setAutoFloor(qreal value);
  [[nodiscard]] QColor gridColor() const { return m_gridColor; }
  void setGridColor(const QColor &color);
  [[nodiscard]] QColor baselineColor() const { return m_baselineColor; }
  void setBaselineColor(const QColor &color);
  [[nodiscard]] qreal lineWidth() const { return m_lineWidth; }
  void setLineWidth(qreal width);
  [[nodiscard]] qreal scaleMax() const { return m_scaleMax; }
  [[nodiscard]] bool hasData() const { return m_hasData; }
  [[nodiscard]] int paintCount() const { return m_paintCount; }

  void paint(QPainter *painter) override;

Q_SIGNALS:
  void storeChanged();
  void optionsChanged();
  void scaleMaxChanged();
  void painted();

protected:
  void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
  void rebuild();
  [[nodiscard]] double normalize(double value) const;
  [[nodiscard]] QColor seriesColor(int index) const;

  QPointer<HistoryStore> m_store;
  QStringList m_channels;
  QVariantList m_colorList;
  QVariantList m_gradientList;
  QList<QColor> m_colors;
  QList<QColor> m_gradient;
  QString m_style = QStringLiteral("area");
  int m_windowSeconds = 60;
  bool m_grid = true;
  QString m_scale = QStringLiteral("auto");
  bool m_smooth = false;
  qreal m_fixedMax = 100.0;
  qreal m_autoFloor = 0.0;
  QColor m_gridColor{128, 128, 128, 60};
  QColor m_baselineColor{128, 128, 128, 120};
  qreal m_lineWidth = 1.5;

  QVector<QVector<double>> m_data; // per channel, oldest column first
  qreal m_scaleMax = 100.0;
  bool m_hasData = false;
  int m_paintCount = 0;
};

} // namespace QindaQt::SystemMonitor

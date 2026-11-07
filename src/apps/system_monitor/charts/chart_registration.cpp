// SPDX-License-Identifier: GPL-3.0-or-later
#include "chart_registration.h"

#include "chart_item.h"
#include "heatmap_item.h"

#include <QtQml/qqml.h>

namespace QindaQt::SystemMonitor {

void registerChartTypes() {
  static const bool done = [] {
    qmlRegisterType<ChartItem>("QindaQt.SystemMonitor", 1, 0, "ChartItem");
    qmlRegisterType<HeatmapItem>("QindaQt.SystemMonitor", 1, 0, "HeatmapItem");
    qmlRegisterUncreatableType<HistoryStore>("QindaQt.SystemMonitor", 1, 0, "HistoryStore",
                                             QStringLiteral("owned by the application"));
    return true;
  }();
  static_cast<void>(done);
}

} // namespace QindaQt::SystemMonitor

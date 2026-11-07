// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace QindaQt::SystemMonitor {

/// Registers ChartItem and HeatmapItem as QindaQt.SystemMonitor 1.0 types.
/// Idempotent. The application and the QML tests call it before loading QML
/// so both resolve the same type names without linking the executable.
void registerChartTypes();

} // namespace QindaQt::SystemMonitor

# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

# History, display preferences and sensor policy are plain C++ with no
# window; ChartItem/HeatmapItem are the only Qt Quick parts. Tests link this
# library without the executable or its QML module.
qt_add_library(qindaqt_system_monitor_charts STATIC
    ring_series.cpp ring_series.h
    history_store.cpp history_store.h
    display_preferences.cpp display_preferences.h
    sensor_catalog.cpp sensor_catalog.h
    chart_common.h
    chart_item.cpp chart_item.h
    heatmap_item.cpp heatmap_item.h
    chart_registration.cpp chart_registration.h
)
add_library(QindaQt::SystemMonitorCharts ALIAS qindaqt_system_monitor_charts)
target_include_directories(qindaqt_system_monitor_charts PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qindaqt_system_monitor_charts
    PUBLIC Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_features(qindaqt_system_monitor_charts PUBLIC cxx_std_20)
set_target_properties(qindaqt_system_monitor_charts
    PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON AUTOUC OFF)
qindaqt_enable_warnings(qindaqt_system_monitor_charts)

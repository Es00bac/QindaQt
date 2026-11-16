# SPDX-License-Identifier: GPL-3.0-or-later

# AGENT-NOTE: these tests load the real qml/Dashboard.qml from the source
# tree against fake telemetry (dashboard_fixture.h), so they need no display,
# no running desktop and no installed System Monitor -- only the QindaTK QML
# module that the application itself imports. They run under offscreen with
# the software scene graph.
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Test Quick)

set(SYSTEM_MONITOR_QML_SOURCE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/apps/system_monitor/qml")
cmake_path(NORMAL_PATH SYSTEM_MONITOR_QML_SOURCE_DIR)

function(qindaqt_system_monitor_dashboard_test name source)
    qt_add_executable(${name} ${source} dashboard_fixture.h)
    target_link_libraries(${name}
        PRIVATE QindaQt::SystemMonitorView QindaQt::SystemMonitorCharts Qt6::Test Qt6::Quick)
    target_compile_definitions(${name}
        PRIVATE SYSTEM_MONITOR_QML_DIR="${SYSTEM_MONITOR_QML_SOURCE_DIR}")
    target_compile_features(${name} PRIVATE cxx_std_20)
    set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF AUTOUIC OFF)
    qindaqt_enable_warnings(${name})
endfunction()

qindaqt_system_monitor_dashboard_test(qindaqt_system_monitor_dashboard_layout_tests
    tst_dashboard_layout.cpp)
qindaqt_system_monitor_dashboard_test(qindaqt_system_monitor_dashboard_large_text_tests
    tst_dashboard_large_text.cpp)
qindaqt_system_monitor_dashboard_test(qindaqt_system_monitor_chart_rendering_tests
    tst_chart_rendering.cpp)

set(_offscreen "QT_QPA_PLATFORM=offscreen" "QT_QUICK_BACKEND=software")
# One run per scale factor; sizes inside the test are logical, so 1280x720 at
# 1.5 and 2 are the 1080p and 1440p physical cases.
foreach(scale 1 1.5 2)
    add_test(NAME qindaqt.system-monitor-dashboard-layout-x${scale}
        COMMAND qindaqt_system_monitor_dashboard_layout_tests)
    set_tests_properties(qindaqt.system-monitor-dashboard-layout-x${scale}
        PROPERTIES LABELS "system-monitor;layout" TIMEOUT 60
                   ENVIRONMENT "${_offscreen};QT_SCALE_FACTOR=${scale}")
endforeach()
add_test(NAME qindaqt.system-monitor-chart-rendering
    COMMAND qindaqt_system_monitor_chart_rendering_tests)
set_tests_properties(qindaqt.system-monitor-chart-rendering
    PROPERTIES LABELS "system-monitor;charts" TIMEOUT 60
               ENVIRONMENT "${_offscreen}")
add_test(NAME qindaqt.system-monitor-dashboard-large-text
    COMMAND qindaqt_system_monitor_dashboard_large_text_tests)
set_tests_properties(qindaqt.system-monitor-dashboard-large-text
    PROPERTIES LABELS "system-monitor;layout" TIMEOUT 60
               ENVIRONMENT "${_offscreen}")

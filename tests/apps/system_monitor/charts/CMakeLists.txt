# SPDX-License-Identifier: GPL-3.0-or-later

# History ring buffer + store, display preferences and sensor catalog: no
# window, so they run without a platform plugin. AUTOMOC is needed for the
# in-source test classes.
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Test)

foreach(name ring_series display_preferences sensor_catalog)
    qt_add_executable(qindaqt_system_monitor_${name}_tests tst_${name}.cpp)
    target_link_libraries(qindaqt_system_monitor_${name}_tests
        PRIVATE QindaQt::SystemMonitorCharts Qt6::Test)
    target_compile_features(qindaqt_system_monitor_${name}_tests PRIVATE cxx_std_20)
    set_target_properties(qindaqt_system_monitor_${name}_tests
        PROPERTIES CXX_EXTENSIONS OFF AUTOUIC OFF)
    qindaqt_enable_warnings(qindaqt_system_monitor_${name}_tests)
    string(REPLACE "_" "-" label "${name}")
    add_test(NAME qindaqt.system-monitor-${label}
        COMMAND qindaqt_system_monitor_${name}_tests)
    set_tests_properties(qindaqt.system-monitor-${label}
        PROPERTIES LABELS "system-monitor;charts"
                   ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

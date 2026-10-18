# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_system_telemetry_tests tst_system_telemetry.cpp)
target_link_libraries(qindaqt_system_telemetry_tests PRIVATE QindaQt::SystemTelemetry Qt6::Test)
qindaqt_enable_warnings(qindaqt_system_telemetry_tests)
add_test(NAME qindaqt.system-telemetry COMMAND qindaqt_system_telemetry_tests)
set_tests_properties(qindaqt.system-telemetry PROPERTIES TIMEOUT 20 LABELS "platform;telemetry;screensaver")
qt_add_executable(qindaqt_telemetry_probe telemetry_probe.cpp)
target_link_libraries(qindaqt_telemetry_probe PRIVATE QindaQt::SystemTelemetry Qt6::Core)
qindaqt_enable_warnings(qindaqt_telemetry_probe)

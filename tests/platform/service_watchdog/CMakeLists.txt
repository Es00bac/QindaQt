# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_service_watchdog_tests tst_systemd_watchdog.cpp)
target_link_libraries(qindaqt_service_watchdog_tests PRIVATE QindaQt::ServiceWatchdog Qt6::Test)
qindaqt_enable_warnings(qindaqt_service_watchdog_tests)
add_test(NAME qindaqt.service-watchdog COMMAND qindaqt_service_watchdog_tests)
set_tests_properties(qindaqt.service-watchdog PROPERTIES TIMEOUT 30 LABELS "platform;session;service")

# ADR-0445: a service whose bus is lost exits with a failure status.
find_program(DBUS_DAEMON_EXECUTABLE dbus-daemon REQUIRED)
qt_add_executable(qindaqt_bus_loss_exit_tests tst_bus_loss_exit.cpp)
target_link_libraries(qindaqt_bus_loss_exit_tests
    PRIVATE QindaQt::ServiceWatchdog Qt6::DBus Qt6::Test)
target_compile_definitions(qindaqt_bus_loss_exit_tests PRIVATE
    QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}")
qindaqt_enable_warnings(qindaqt_bus_loss_exit_tests)
add_test(NAME qindaqt.service-bus-loss-exit COMMAND qindaqt_bus_loss_exit_tests)
set_tests_properties(qindaqt.service-bus-loss-exit PROPERTIES
    TIMEOUT 60 LABELS "platform;session;service;dbus")

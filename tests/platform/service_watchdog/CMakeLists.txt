# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_service_watchdog_tests tst_systemd_watchdog.cpp)
target_link_libraries(qindaqt_service_watchdog_tests PRIVATE QindaQt::ServiceWatchdog Qt6::Test)
qindaqt_enable_warnings(qindaqt_service_watchdog_tests)
add_test(NAME qindaqt.service-watchdog COMMAND qindaqt_service_watchdog_tests)
set_tests_properties(qindaqt.service-watchdog PROPERTIES TIMEOUT 30 LABELS "platform;session;service")

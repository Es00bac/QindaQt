# SPDX-License-Identifier: GPL-3.0-or-later
foreach(test IN ITEMS logind_sleep_transport sleep_coordinator sleep_modes)
  qt_add_executable(qindaqt_${test}_tests tst_${test}.cpp sleep_test_support.h)
  target_link_libraries(qindaqt_${test}_tests PRIVATE QindaQt::NativeSleep
    QindaQt::NativeLockService QindaQt::SessionLockState QindaQt::CompositorAttachment
    QindaQt::CompositorNames qindaqt_settings_screensaver Qt6::Test)
  target_compile_definitions(qindaqt_${test}_tests PRIVATE
    QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}")
  qindaqt_enable_warnings(qindaqt_${test}_tests)
  add_test(NAME qindaqt.${test} COMMAND qindaqt_${test}_tests)
  set_tests_properties(qindaqt.${test} PROPERTIES TIMEOUT 45 LABELS "session;lock;power;dbus"
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")
endforeach()

qt_add_executable(qindaqt_preferred_sleep_mode_tests tst_preferred_sleep_mode.cpp ../../support/settings_client_fixture.h)
target_link_libraries(qindaqt_preferred_sleep_mode_tests PRIVATE QindaQt::NativeSleep Qt6::Test)
qindaqt_enable_warnings(qindaqt_preferred_sleep_mode_tests)
add_test(NAME qindaqt.preferred-sleep-mode COMMAND qindaqt_preferred_sleep_mode_tests)

qt_add_executable(qindaqt_preferred_sleep_handoff_tests tst_preferred_sleep_handoff.cpp
    sleep_test_support.h ../../support/settings_client_fixture.h)
target_link_libraries(qindaqt_preferred_sleep_handoff_tests PRIVATE QindaQt::NativeSleep
    QindaQt::NativeLockService QindaQt::SessionLockState QindaQt::CompositorAttachment
    QindaQt::CompositorNames qindaqt_settings_screensaver Qt6::Test)
target_compile_definitions(qindaqt_preferred_sleep_handoff_tests PRIVATE
    QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}")
qindaqt_enable_warnings(qindaqt_preferred_sleep_handoff_tests)
add_test(NAME qindaqt.preferred-sleep-handoff COMMAND qindaqt_preferred_sleep_handoff_tests)
set_tests_properties(qindaqt.preferred-sleep-handoff PROPERTIES TIMEOUT 30 LABELS "session;lock;power;dbus"
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")

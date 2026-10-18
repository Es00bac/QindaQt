# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(qindaqt_desktop_shortcut_set_tests tst_desktop_shortcut_set.cpp)
target_link_libraries(qindaqt_desktop_shortcut_set_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_desktop_shortcut_set_tests)
add_test(NAME qindaqt.session-desktop-controls-shortcut-set
    COMMAND qindaqt_desktop_shortcut_set_tests)
set_tests_properties(qindaqt.session-desktop-controls-shortcut-set PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_volume_key_controller_tests
    tst_volume_key_controller.cpp fake_audio_transport.h)
target_link_libraries(qindaqt_volume_key_controller_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_volume_key_controller_tests)
add_test(NAME qindaqt.session-desktop-controls-volume-keys
    COMMAND qindaqt_volume_key_controller_tests)
set_tests_properties(qindaqt.session-desktop-controls-volume-keys PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_mic_mute_key_controller_tests
    tst_mic_mute_key_controller.cpp fake_audio_transport.h)
target_link_libraries(qindaqt_mic_mute_key_controller_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_mic_mute_key_controller_tests)
add_test(NAME qindaqt.session-desktop-controls-mic-mute-key
    COMMAND qindaqt_mic_mute_key_controller_tests)
set_tests_properties(qindaqt.session-desktop-controls-mic-mute-key PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_airplane_mode_key_controller_tests
    tst_airplane_mode_key_controller.cpp)
target_include_directories(qindaqt_airplane_mode_key_controller_tests
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../services/network_protocol")
target_link_libraries(qindaqt_airplane_mode_key_controller_tests
    PRIVATE qindaqt_desktop_controls QindaQt::NetworkClient Qt6::Test)
qindaqt_enable_warnings(qindaqt_airplane_mode_key_controller_tests)
add_test(NAME qindaqt.session-desktop-controls-airplane-mode-key
    COMMAND qindaqt_airplane_mode_key_controller_tests)
set_tests_properties(qindaqt.session-desktop-controls-airplane-mode-key PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_brightness_key_controller_tests
    tst_brightness_key_controller.cpp)
target_link_libraries(qindaqt_brightness_key_controller_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
target_compile_definitions(qindaqt_brightness_key_controller_tests PRIVATE
    QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch")
qindaqt_enable_warnings(qindaqt_brightness_key_controller_tests)
add_test(NAME qindaqt.session-desktop-controls-brightness-keys
    COMMAND qindaqt_brightness_key_controller_tests)
set_tests_properties(qindaqt.session-desktop-controls-brightness-keys PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_idle_display_preferences_tests
    tst_idle_display_preferences.cpp)
target_link_libraries(qindaqt_idle_display_preferences_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_idle_display_preferences_tests)
add_test(NAME qindaqt.session-desktop-controls-idle-preferences
    COMMAND qindaqt_idle_display_preferences_tests)
set_tests_properties(qindaqt.session-desktop-controls-idle-preferences PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_idle_display_policy_tests tst_idle_display_policy.cpp)
target_link_libraries(qindaqt_idle_display_policy_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_idle_display_policy_tests)
add_test(NAME qindaqt.session-desktop-controls-idle-policy
    COMMAND qindaqt_idle_display_policy_tests)
set_tests_properties(qindaqt.session-desktop-controls-idle-policy PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_screenshot_launcher_tests tst_screenshot_launcher.cpp)
target_link_libraries(qindaqt_screenshot_launcher_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_screenshot_launcher_tests)
add_test(NAME qindaqt.session-desktop-controls-screenshot-launcher
    COMMAND qindaqt_screenshot_launcher_tests)
set_tests_properties(qindaqt.session-desktop-controls-screenshot-launcher PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_settings1_idle_preferences_tests
    tst_settings1_idle_preferences.cpp)
target_link_libraries(qindaqt_settings1_idle_preferences_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_settings1_idle_preferences_tests)
add_test(NAME qindaqt.session-desktop-controls-settings1-idle-preferences
    COMMAND qindaqt_settings1_idle_preferences_tests)
set_tests_properties(qindaqt.session-desktop-controls-settings1-idle-preferences PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_settings1_screensaver_preferences_tests
    tst_settings1_screensaver_preferences.cpp)
target_link_libraries(qindaqt_settings1_screensaver_preferences_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_settings1_screensaver_preferences_tests)
add_test(NAME qindaqt.session-desktop-controls-settings1-screensaver-preferences
    COMMAND qindaqt_settings1_screensaver_preferences_tests)
set_tests_properties(qindaqt.session-desktop-controls-settings1-screensaver-preferences PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

qt_add_executable(qindaqt_screensaver_catalog_tests
    tst_screensaver_catalog.cpp)
target_link_libraries(qindaqt_screensaver_catalog_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_screensaver_catalog_tests)
add_test(NAME qindaqt.session-desktop-controls-screensaver-catalog
    COMMAND qindaqt_screensaver_catalog_tests)
set_tests_properties(qindaqt.session-desktop-controls-screensaver-catalog PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model;screensaver")

qt_add_executable(qindaqt_powerdevil_idle_preferences_binding_tests
    tst_powerdevil_idle_preferences_binding.cpp)
target_link_libraries(qindaqt_powerdevil_idle_preferences_binding_tests
    PRIVATE qindaqt_desktop_controls QindaQt::PowerDevilIdle Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_powerdevil_idle_preferences_binding_tests)
add_test(NAME qindaqt.session-desktop-controls-powerdevil-binding
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_powerdevil_idle_preferences_binding_tests>)
set_tests_properties(qindaqt.session-desktop-controls-powerdevil-binding PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    TIMEOUT 45
    LABELS "session;session-desktop-controls;dbus;power")

qt_add_executable(qindaqt_powerdevil_brightness_feedback_observer_tests
    tst_powerdevil_brightness_feedback_observer.cpp)
target_link_libraries(qindaqt_powerdevil_brightness_feedback_observer_tests
    PRIVATE qindaqt_desktop_controls Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_powerdevil_brightness_feedback_observer_tests)
add_test(NAME qindaqt.session-desktop-controls-powerdevil-brightness-feedback
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_powerdevil_brightness_feedback_observer_tests>)
set_tests_properties(qindaqt.session-desktop-controls-powerdevil-brightness-feedback PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    TIMEOUT 45
    LABELS "session;session-desktop-controls;dbus;power")

qt_add_executable(qindaqt_freedesktop_feedback_notifier_tests
    tst_freedesktop_feedback_notifier.cpp)
target_link_libraries(qindaqt_freedesktop_feedback_notifier_tests
    PRIVATE qindaqt_desktop_controls Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_freedesktop_feedback_notifier_tests)
add_test(NAME qindaqt.session-desktop-controls-feedback-notifier
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_freedesktop_feedback_notifier_tests>)
set_tests_properties(qindaqt.session-desktop-controls-feedback-notifier PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    TIMEOUT 45
    LABELS "session;session-desktop-controls;dbus")

qt_add_executable(qindaqt_battery_notification_policy_tests
    tst_battery_notification_policy.cpp)
target_link_libraries(qindaqt_battery_notification_policy_tests
    PRIVATE qindaqt_desktop_controls QindaQt::PowerClient Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_battery_notification_policy_tests)
add_test(NAME qindaqt.session-desktop-controls-battery-notifications
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_battery_notification_policy_tests>)
set_tests_properties(qindaqt.session-desktop-controls-battery-notifications PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    TIMEOUT 45
    LABELS "session;session-desktop-controls;dbus;power")
# Tablet mapping policy over in-memory fakes: no bus, no device, no
# compositor. The rows state the promises the feature makes — map once,
# announce once, never override a user's choice.
qt_add_executable(qindaqt_tablet_mapping_policy_tests
    tst_tablet_mapping_policy.cpp fake_tablet_authority.h)
target_link_libraries(qindaqt_tablet_mapping_policy_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_tablet_mapping_policy_tests)
add_test(NAME qindaqt.session-desktop-controls-tablet-policy
    COMMAND qindaqt_tablet_mapping_policy_tests)
set_tests_properties(qindaqt.session-desktop-controls-tablet-policy PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

# ADR-0285 in the session: rotation and areas follow the screen a tablet
# reaches, re-based on every output change, over the same in-memory fakes.
qt_add_executable(qindaqt_tablet_orientation_policy_tests
    tst_tablet_orientation_policy.cpp fake_tablet_authority.h)
target_link_libraries(qindaqt_tablet_orientation_policy_tests
    PRIVATE qindaqt_desktop_controls Qt6::Test)
qindaqt_enable_warnings(qindaqt_tablet_orientation_policy_tests)
add_test(NAME qindaqt.session-desktop-controls-tablet-orientation
    COMMAND qindaqt_tablet_orientation_policy_tests)
set_tests_properties(qindaqt.session-desktop-controls-tablet-orientation PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;model")

# The pen-display announcement and its actions against a private bus.
find_program(QINDAQT_DBUS_DAEMON_EXECUTABLE NAMES dbus-daemon REQUIRED)
qt_add_executable(qindaqt_tablet_arrival_notifier_tests
    tst_tablet_arrival_notifier.cpp)
target_compile_definitions(qindaqt_tablet_arrival_notifier_tests
    PRIVATE QINDAQT_DBUS_DAEMON_EXECUTABLE="${QINDAQT_DBUS_DAEMON_EXECUTABLE}")
target_link_libraries(qindaqt_tablet_arrival_notifier_tests
    PRIVATE qindaqt_desktop_controls Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_tablet_arrival_notifier_tests)
add_test(NAME qindaqt.session-desktop-controls-tablet-notification
    COMMAND qindaqt_tablet_arrival_notifier_tests)
set_tests_properties(qindaqt.session-desktop-controls-tablet-notification
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "session;session-desktop-controls;dbus" TIMEOUT 60 RUN_SERIAL TRUE)



qt_add_executable(qindaqt_screensaver_manifest_tests tst_screensaver_manifest.cpp)
target_link_libraries(qindaqt_screensaver_manifest_tests PRIVATE QindaQt::DesktopControls Qt6::Test)
qindaqt_enable_warnings(qindaqt_screensaver_manifest_tests)
add_test(NAME qindaqt.screensaver-manifest COMMAND qindaqt_screensaver_manifest_tests)

if(TARGET QindaQt::DesktopControlsProduction)
    qt_add_executable(qindaqt_saver_activity_gate_tests tst_saver_activity_gate.cpp)
    target_link_libraries(qindaqt_saver_activity_gate_tests PRIVATE QindaQt::DesktopControlsProduction Qt6::Test)
    target_compile_definitions(qindaqt_saver_activity_gate_tests PRIVATE QINDAQT_DBUS_DAEMON_EXECUTABLE="${QINDAQT_DBUS_DAEMON_EXECUTABLE}")
    qindaqt_enable_warnings(qindaqt_saver_activity_gate_tests)
    add_test(NAME qindaqt.saver-activity-gate COMMAND qindaqt_saver_activity_gate_tests)
    set_tests_properties(qindaqt.saver-activity-gate PROPERTIES LABELS "screensaver;power;dbus" TIMEOUT 20)
endif()

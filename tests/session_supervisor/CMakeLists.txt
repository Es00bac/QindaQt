# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(
    qindaqt_session_token_child_helper
    session_token_child_helper.cpp
)
target_link_libraries(
    qindaqt_session_token_child_helper
    PRIVATE QindaQt::NotificationPresentationProtocol QindaQt::ServiceWatchdog Qt6::Core Qt6::DBus
)
qindaqt_enable_warnings(qindaqt_session_token_child_helper)

qt_add_executable(
    qindaqt_session_parent_death_helper
    session_parent_death_helper.cpp
)
target_link_libraries(
    qindaqt_session_parent_death_helper
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Core
)
qindaqt_enable_warnings(qindaqt_session_parent_death_helper)

qt_add_executable(
    qindaqt_session_plain_child_helper
    session_plain_child_helper.cpp
)
target_link_libraries(qindaqt_session_plain_child_helper PRIVATE Qt6::Core)
qindaqt_enable_warnings(qindaqt_session_plain_child_helper)

qt_add_executable(
    qindaqt_session_supervisor_tests
    tst_session_process_supervisor.cpp
)
target_link_libraries(
    qindaqt_session_supervisor_tests
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Test
)
target_compile_definitions(
    qindaqt_session_supervisor_tests
    PRIVATE
        QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
        QINDAQT_SESSION_PARENT_DEATH_HELPER="$<TARGET_FILE:qindaqt_session_parent_death_helper>"
        QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>"
        QINDAQT_SESSION1_XML="${PROJECT_SOURCE_DIR}/src/session_supervisor/org.qindaqt.Session1.xml"
)
add_dependencies(
    qindaqt_session_supervisor_tests
    qindaqt_session_token_child_helper
    qindaqt_session_parent_death_helper
    qindaqt_session_plain_child_helper
)
qindaqt_enable_warnings(qindaqt_session_supervisor_tests)
add_test(
    NAME qindaqt.session-supervisor
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_session_supervisor_tests>
)
set_tests_properties(
    qindaqt.session-supervisor PROPERTIES
        TIMEOUT 120
        LABELS "session;service;dbus"
        ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
)

# ADR-0445: the optional children (secret agent, desktop controls, polkit agent,
# Welcome) under the real supervisor. Split from the test above so each file stays
# inside the source-shape limit and names one contract.
qt_add_executable(qindaqt_session_optional_children_tests tst_session_optional_children.cpp)
target_link_libraries(qindaqt_session_optional_children_tests
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_session_optional_children_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_session_optional_children_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_session_optional_children_tests)
add_test(
    NAME qindaqt.session-optional-children
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_session_optional_children_tests>
)
set_tests_properties(
    qindaqt.session-optional-children PROPERTIES
        TIMEOUT 120
        LABELS "session;service;dbus"
        ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
)

# ADR-0445: optional children restart without limit, paced; a host crash no
# longer ends the session.
qt_add_executable(qindaqt_optional_session_child_tests tst_optional_session_child.cpp)
target_link_libraries(qindaqt_optional_session_child_tests PRIVATE
    QindaQt::SessionSupervisorSupport QindaQt::RecoveryBackoff Qt6::Test)
target_compile_definitions(qindaqt_optional_session_child_tests PRIVATE
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_optional_session_child_tests qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_optional_session_child_tests)
add_test(NAME qindaqt.session-optional-child COMMAND qindaqt_optional_session_child_tests)
set_tests_properties(qindaqt.session-optional-child PROPERTIES
    TIMEOUT 60 LABELS "session;service")

qt_add_executable(qindaqt_notification_host_recovery_tests tst_notification_host_recovery.cpp)
target_link_libraries(qindaqt_notification_host_recovery_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_notification_host_recovery_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>")
add_dependencies(qindaqt_notification_host_recovery_tests qindaqt_session_token_child_helper)
qindaqt_enable_warnings(qindaqt_notification_host_recovery_tests)
add_test(NAME qindaqt.session-notification-host-recovery
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_notification_host_recovery_tests>)
set_tests_properties(qindaqt.session-notification-host-recovery PROPERTIES
    TIMEOUT 90 LABELS "session;service;dbus")

# ADR-0445: a shell that is alive but no longer running its event loop.
qt_add_executable(qindaqt_shell_liveness_monitor_tests tst_shell_liveness_monitor.cpp)
target_include_directories(qindaqt_shell_liveness_monitor_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_shell_liveness_monitor_tests PRIVATE
    QindaQt::SessionSupervisorSupport QindaQt::RecoveryBackoff Qt6::Test)
qindaqt_enable_warnings(qindaqt_shell_liveness_monitor_tests)
add_test(NAME qindaqt.session-shell-liveness-monitor COMMAND qindaqt_shell_liveness_monitor_tests)
set_tests_properties(qindaqt.session-shell-liveness-monitor PROPERTIES
    TIMEOUT 30 LABELS "session;service")

qt_add_executable(qindaqt_shell_liveness_response_tests tst_shell_liveness_response.cpp)
target_include_directories(qindaqt_shell_liveness_response_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_shell_liveness_response_tests PRIVATE
    QindaQt::SessionSupervisorSupport QindaQt::RecoveryBackoff Qt6::Test)
qindaqt_enable_warnings(qindaqt_shell_liveness_response_tests)
add_test(NAME qindaqt.session-shell-liveness-response COMMAND qindaqt_shell_liveness_response_tests)
set_tests_properties(qindaqt.session-shell-liveness-response PROPERTIES
    TIMEOUT 30 LABELS "session;service")

qt_add_executable(qindaqt_shell_liveness_tests tst_shell_liveness.cpp)
target_link_libraries(qindaqt_shell_liveness_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_shell_liveness_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>")
add_dependencies(qindaqt_shell_liveness_tests qindaqt_session_token_child_helper)
qindaqt_enable_warnings(qindaqt_shell_liveness_tests)
add_test(NAME qindaqt.session-shell-liveness
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_shell_liveness_tests>)
set_tests_properties(qindaqt.session-shell-liveness PROPERTIES
    TIMEOUT 120 LABELS "session;service;dbus")

qt_add_executable(qindaqt_polkit_agent_selection_tests tst_polkit_agent_selection.cpp)
target_link_libraries(qindaqt_polkit_agent_selection_tests
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Core Qt6::Test)
qindaqt_enable_warnings(qindaqt_polkit_agent_selection_tests)
add_test(NAME qindaqt.session-polkit-agent-selection
    COMMAND qindaqt_polkit_agent_selection_tests)
set_tests_properties(qindaqt.session-polkit-agent-selection PROPERTIES
    LABELS "session;model")

qt_add_executable(qindaqt_session_activation_publisher session_activation_publisher.cpp)
target_include_directories(qindaqt_session_activation_publisher PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_session_activation_publisher PRIVATE QindaQt::SessionSupervisorSupport)
qindaqt_enable_warnings(qindaqt_session_activation_publisher)
qt_add_executable(qindaqt_activation_environment_tests tst_activation_environment.cpp)
target_link_libraries(qindaqt_activation_environment_tests PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
target_compile_definitions(qindaqt_activation_environment_tests PRIVATE
    QINDAQT_ACTIVATION_PUBLISHER="$<TARGET_FILE:qindaqt_session_activation_publisher>")
add_dependencies(qindaqt_activation_environment_tests qindaqt_session_activation_publisher)
qindaqt_enable_warnings(qindaqt_activation_environment_tests)
add_test(NAME qindaqt.session-activation-environment
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_activation_environment_tests>)
set_tests_properties(qindaqt.session-activation-environment PROPERTIES TIMEOUT 15 LABELS "session;dbus")

qt_add_executable(
    qindaqt_session_resident_service_refresh_publisher
    session_resident_service_refresh_publisher.cpp
)
target_include_directories(
    qindaqt_session_resident_service_refresh_publisher PRIVATE "${PROJECT_SOURCE_DIR}"
)
target_link_libraries(
    qindaqt_session_resident_service_refresh_publisher
    PRIVATE QindaQt::SessionSupervisorSupport
)
qindaqt_enable_warnings(qindaqt_session_resident_service_refresh_publisher)
qt_add_executable(qindaqt_resident_service_refresh_tests tst_resident_service_refresh.cpp)
target_include_directories(qindaqt_resident_service_refresh_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(
    qindaqt_resident_service_refresh_tests
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Core Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_resident_service_refresh_tests
    PRIVATE
        QINDAQT_RESIDENT_SERVICE_REFRESH_PUBLISHER="$<TARGET_FILE:qindaqt_session_resident_service_refresh_publisher>"
)
add_dependencies(
    qindaqt_resident_service_refresh_tests
    qindaqt_session_resident_service_refresh_publisher
)
qindaqt_enable_warnings(qindaqt_resident_service_refresh_tests)
add_test(NAME qindaqt.session-resident-service-refresh
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_resident_service_refresh_tests>)
set_tests_properties(
    qindaqt.session-resident-service-refresh PROPERTIES TIMEOUT 15 LABELS "session;dbus"
)

qt_add_executable(qindaqt_powerdevil_lifetime_tests tst_powerdevil_lifetime.cpp)
target_link_libraries(qindaqt_powerdevil_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_powerdevil_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_powerdevil_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_powerdevil_lifetime_tests)
add_test(NAME qindaqt.session-powerdevil-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_powerdevil_lifetime_tests>)
set_tests_properties(qindaqt.session-powerdevil-lifetime PROPERTIES
    TIMEOUT 20 LABELS "session;service;dbus")

# The input method daemon is a supervised optional child for the same reason
# the XEmbed tray proxy is: QindaQt never activates graphical-session.target,
# and the user manager outlives a logout, so a systemd user unit hung off
# either target is simply never started on the next login.
qt_add_executable(qindaqt_input_method_lifetime_tests
    tst_input_method_lifetime.cpp)
target_link_libraries(qindaqt_input_method_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_input_method_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_input_method_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_input_method_lifetime_tests)
add_test(NAME qindaqt.session-input-method-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_input_method_lifetime_tests>)
set_tests_properties(qindaqt.session-input-method-lifetime PROPERTIES
    TIMEOUT 20 LABELS "session;service;dbus")

# The XEmbed tray proxy is a supervised optional child, not a systemd unit;
# these rows pin that it starts, restarts after a crash, stops with the session, and
# stays genuinely optional when it is not installed.
qt_add_executable(qindaqt_xembed_tray_proxy_lifetime_tests
    tst_xembed_tray_proxy_lifetime.cpp)
target_link_libraries(qindaqt_xembed_tray_proxy_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_xembed_tray_proxy_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_xembed_tray_proxy_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_xembed_tray_proxy_lifetime_tests)
add_test(NAME qindaqt.session-xembed-tray-proxy-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_xembed_tray_proxy_lifetime_tests>)
set_tests_properties(qindaqt.session-xembed-tray-proxy-lifetime PROPERTIES
    TIMEOUT 30 LABELS "session;service;dbus")

qt_add_executable(qindaqt_removable_media_lifetime_tests tst_removable_media_lifetime.cpp)
target_link_libraries(qindaqt_removable_media_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_removable_media_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_removable_media_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_removable_media_lifetime_tests)
add_test(NAME qindaqt.session-removable-media-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_removable_media_lifetime_tests>)
set_tests_properties(qindaqt.session-removable-media-lifetime PROPERTIES
    TIMEOUT 30 LABELS "session;service;dbus"
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")

# A unit whose only activation is `WantedBy=graphical-session.target` is
# started by nothing in a QindaQt session, which is how the tray proxy shipped
# without ever running. Source shape, so it costs nothing and catches the next
# unit to make the same mistake rather than only this one.
add_test(
    NAME qindaqt.session-child-startup
    # AGENT-GUARD: quote the WHOLE argument, not the value. Written as
    # -DSOURCE_ROOT="${CMAKE_SOURCE_DIR}" the quote characters end up inside
    # the value, so the script receives a path that begins with a literal `"`,
    # every file(GLOB) under it matches nothing, and the check reports the
    # tree as empty rather than reporting itself as misconfigured.
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_session_child_startup.cmake"
)
set_tests_properties(qindaqt.session-child-startup PROPERTIES
    TIMEOUT 120 LABELS "session;contract;pure")

qt_add_executable(qindaqt_autostart_catalog_tests tst_autostart_catalog.cpp)
target_link_libraries(qindaqt_autostart_catalog_tests PRIVATE
    QindaQt::SessionAutostart Qt6::Core Qt6::Test)
qindaqt_enable_warnings(qindaqt_autostart_catalog_tests)
add_test(NAME qindaqt.session-autostart-catalog
    COMMAND qindaqt_autostart_catalog_tests)
set_tests_properties(qindaqt.session-autostart-catalog PROPERTIES
    TIMEOUT 30 LABELS "session;autostart;pure")

qt_add_executable(qindaqt_session_autostart_child_helper
    session_autostart_child_helper.cpp)
target_link_libraries(qindaqt_session_autostart_child_helper PRIVATE Qt6::Core)
qindaqt_enable_warnings(qindaqt_session_autostart_child_helper)
qt_add_executable(qindaqt_session_autostart_lifetime_tests
    tst_session_autostart_lifetime.cpp)
target_link_libraries(qindaqt_session_autostart_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Core Qt6::Test)
target_compile_definitions(qindaqt_session_autostart_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_AUTOSTART_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_autostart_child_helper>")
add_dependencies(qindaqt_session_autostart_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_autostart_child_helper)
qindaqt_enable_warnings(qindaqt_session_autostart_lifetime_tests)
add_test(NAME qindaqt.session-autostart-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_session_autostart_lifetime_tests>)
set_tests_properties(qindaqt.session-autostart-lifetime PROPERTIES
    TIMEOUT 40 LABELS "session;autostart;dbus"
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")

qt_add_executable(qindaqt_session_activation_policy_tests tst_session_activation_policy.cpp)
target_include_directories(qindaqt_session_activation_policy_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_session_activation_policy_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
qindaqt_enable_warnings(qindaqt_session_activation_policy_tests)
add_test(NAME qindaqt.session-activation-policy
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_session_activation_policy_tests>)
set_tests_properties(qindaqt.session-activation-policy PROPERTIES TIMEOUT 15 LABELS "session;dbus")

# Night Light remains available with Settings closed; the compositor session
# supervises its D-Bus-activated authority through the session lifetime.
qt_add_executable(qindaqt_night_light_lifetime_tests tst_night_light_lifetime.cpp)
target_link_libraries(qindaqt_night_light_lifetime_tests PRIVATE
    QindaQt::SessionSupervisorSupport Qt6::Test)
target_compile_definitions(qindaqt_night_light_lifetime_tests PRIVATE
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_PLAIN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_plain_child_helper>")
add_dependencies(qindaqt_night_light_lifetime_tests
    qindaqt_session_token_child_helper qindaqt_session_plain_child_helper)
qindaqt_enable_warnings(qindaqt_night_light_lifetime_tests)
add_test(NAME qindaqt.session-night-light-lifetime
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_night_light_lifetime_tests>)
set_tests_properties(qindaqt.session-night-light-lifetime PROPERTIES
    TIMEOUT 30 LABELS "session;service;dbus")

qt_add_executable(qindaqt_portal_session_lifetime_tests tst_portal_session_lifetime.cpp)
target_include_directories(qindaqt_portal_session_lifetime_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_portal_session_lifetime_tests PRIVATE QindaQt::SessionSupervisorSupport Qt6::Test)
qindaqt_enable_warnings(qindaqt_portal_session_lifetime_tests)
add_test(NAME qindaqt.session-portal-lifetime COMMAND "${CMAKE_COMMAND}" -E env
    --unset=DBUS_SESSION_BUS_ADDRESS --unset=DBUS_STARTER_ADDRESS --unset=DBUS_STARTER_BUS_TYPE
    dbus-run-session -- $<TARGET_FILE:qindaqt_portal_session_lifetime_tests>)
set_tests_properties(qindaqt.session-portal-lifetime PROPERTIES TIMEOUT 20 RUN_SERIAL TRUE
    ENVIRONMENT "QT_FATAL_WARNINGS=1" LABELS "session;portal;private-bus")

# ADR-0338: actual CLI exclusive failure and nonexclusive child compatibility.
qt_add_executable(qindaqt_session_power_start_probe session_power_start_probe.cpp)
target_link_libraries(qindaqt_session_power_start_probe PRIVATE Qt6::Core)
qindaqt_enable_warnings(qindaqt_session_power_start_probe)
qt_add_executable(qindaqt_native_power_startup_tests tst_native_power_startup.cpp)
target_link_libraries(qindaqt_native_power_startup_tests PRIVATE Qt6::Test Qt6::DBus)
target_compile_definitions(qindaqt_native_power_startup_tests PRIVATE
    QINDAQT_SESSION_EXECUTABLE="$<TARGET_FILE:qindaqt-session>"
    QINDAQT_SESSION_TOKEN_CHILD_HELPER="$<TARGET_FILE:qindaqt_session_token_child_helper>"
    QINDAQT_SESSION_POWER_START_PROBE="$<TARGET_FILE:qindaqt_session_power_start_probe>")
add_dependencies(qindaqt_native_power_startup_tests qindaqt-session
    qindaqt_session_token_child_helper qindaqt_session_power_start_probe)
qindaqt_enable_warnings(qindaqt_native_power_startup_tests)
add_test(NAME qindaqt.native-power-startup
    COMMAND dbus-run-session --config-file=${CMAKE_CURRENT_SOURCE_DIR}/native-power-private-bus.conf
        -- $<TARGET_FILE:qindaqt_native_power_startup_tests>)
set_tests_properties(qindaqt.native-power-startup PROPERTIES TIMEOUT 30
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "session;power;startup;private-bus")

# ADR-0348: bounded replacement admission and exact-owner shutdown.
add_subdirectory(keyring_lifetime)

# ADR0360: replaced Power owner admission, kernel lifetime and bounded return.
qt_add_executable(qindaqt_replaced_power_owner_tests tst_replaced_power_owner.cpp)
target_include_directories(qindaqt_replaced_power_owner_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_replaced_power_owner_tests
    PRIVATE QindaQt::SessionSupervisorSupport Qt6::Core Qt6::DBus Qt6::Test)
target_compile_definitions(qindaqt_replaced_power_owner_tests PRIVATE
    QINDAQT_TEST_POWER_PATH="${KDE_INSTALL_FULL_BINDIR}/qindaqt-power-service"
    QINDAQT_RESIDENT_SERVICE_REFRESH_PUBLISHER="$<TARGET_FILE:qindaqt_session_resident_service_refresh_publisher>")
add_dependencies(qindaqt_replaced_power_owner_tests qindaqt_session_resident_service_refresh_publisher)
qindaqt_enable_warnings(qindaqt_replaced_power_owner_tests)
add_test(NAME qindaqt.session-replaced-power-owner
    COMMAND dbus-run-session -- $<TARGET_FILE:qindaqt_replaced_power_owner_tests>)
set_tests_properties(qindaqt.session-replaced-power-owner
    PROPERTIES TIMEOUT 20 LABELS "session;dbus;power")

# ADR-0379: the real supervisor lock assembly keeps answering through a frozen
# session bus and re-attaches after genuine compositor loss.
find_program(DBUS_DAEMON_EXECUTABLE dbus-daemon REQUIRED)
qt_add_executable(qindaqt_native_lock_recovery_tests tst_native_lock_recovery.cpp)
target_include_directories(qindaqt_native_lock_recovery_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_native_lock_recovery_tests
    PRIVATE QindaQt::SessionSupervisorSupport QindaQt::CompositorNames Qt6::Core Qt6::DBus Qt6::Test)
target_compile_definitions(qindaqt_native_lock_recovery_tests PRIVATE
    QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}")
qindaqt_enable_warnings(qindaqt_native_lock_recovery_tests)
add_test(NAME qindaqt.session-native-lock-recovery COMMAND qindaqt_native_lock_recovery_tests)
set_tests_properties(qindaqt.session-native-lock-recovery
    PROPERTIES TIMEOUT 60 LABELS "session;lock;dbus;private-bus")

# ADR-0445: no session unit may be parked permanently by systemd's start limit,
# and every resident service must be restarted when it hangs. Source shape, so
# it costs nothing and fails for the next unit that forgets, not only these.
add_test(
    NAME qindaqt.unit-recovery-policy
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_unit_recovery_policy.cmake"
)
set_tests_properties(qindaqt.unit-recovery-policy PROPERTIES
    TIMEOUT 120 LABELS "session;contract;pure")

# The same rules must reject the units as they were before ADR-0445 (default
# start limit, no backoff, no watchdog), so the policy test cannot rot into
# something every file passes.
foreach(fixture IN ITEMS
        "audio-service-before-adr-0445.service|watchdog"
        "keyring-before-adr-0445.service|restart")
    string(REPLACE "|" ";" fixture_fields "${fixture}")
    list(GET fixture_fields 0 fixture_file)
    list(GET fixture_fields 1 fixture_kind)
    get_filename_component(fixture_name "${fixture_file}" NAME_WE)
    add_test(
        NAME qindaqt.unit-recovery-policy-rejects-${fixture_name}
        COMMAND "${CMAKE_COMMAND}"
                "-DUNIT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/unit_policy_fixtures/${fixture_file}"
                "-DUNIT_KIND=${fixture_kind}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/check_unit_recovery_policy.cmake"
    )
    set_tests_properties(qindaqt.unit-recovery-policy-rejects-${fixture_name} PROPERTIES
        WILL_FAIL TRUE TIMEOUT 30 LABELS "session;contract;pure")
endforeach()

# ... and a shell main that never pings the supervisor's liveness channel.
add_test(
    NAME qindaqt.unit-recovery-policy-rejects-shell-main-before-adr-0445
    COMMAND "${CMAKE_COMMAND}"
            "-DSHELL_MAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/unit_policy_fixtures/shell-main-before-adr-0445.cpp.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_unit_recovery_policy.cmake"
)
set_tests_properties(qindaqt.unit-recovery-policy-rejects-shell-main-before-adr-0445 PROPERTIES
    WILL_FAIL TRUE TIMEOUT 30 LABELS "session;contract;pure")

# ... and a service main that still connects Disconnected to quit() (exit 0).
add_test(
    NAME qindaqt.unit-recovery-policy-rejects-audio-main-before-adr-0445
    COMMAND "${CMAKE_COMMAND}"
            "-DMAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/unit_policy_fixtures/audio-main-before-adr-0445.cpp.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_unit_recovery_policy.cmake"
)
set_tests_properties(qindaqt.unit-recovery-policy-rejects-audio-main-before-adr-0445 PROPERTIES
    WILL_FAIL TRUE TIMEOUT 30 LABELS "session;contract;pure")

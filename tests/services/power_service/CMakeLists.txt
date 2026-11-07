# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(
    qindaqt_power_service_publication_tests
    tst_power_service_publication.cpp
    support/fake_power_collaborators.h
)
target_link_libraries(
    qindaqt_power_service_publication_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_service_publication_tests)
add_test(
    NAME qindaqt.power-service-publication
    COMMAND qindaqt_power_service_publication_tests
)
set_tests_properties(
    qindaqt.power-service-publication
    PROPERTIES LABELS "service;power" TIMEOUT 20
)

qt_add_executable(
    qindaqt_power_service_operation_tests
    tst_power_service_operations.cpp
    support/fake_power_collaborators.h
)
target_link_libraries(
    qindaqt_power_service_operation_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_service_operation_tests)
add_test(
    NAME qindaqt.power-service-operations
    COMMAND qindaqt_power_service_operation_tests
)
set_tests_properties(
    qindaqt.power-service-operations
    PROPERTIES LABELS "service;power" TIMEOUT 20
)

qt_add_executable(
    qindaqt_power_service_residency_tests
    tst_power_service_residency.cpp
    support/fake_power_collaborators.h
)
target_link_libraries(
    qindaqt_power_service_residency_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_service_residency_tests)
add_test(
    NAME qindaqt.power-service-residency
    COMMAND qindaqt_power_service_residency_tests
)
set_tests_properties(
    qindaqt.power-service-residency
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 30
)

qt_add_executable(
    qindaqt_power_sysfs_backlight_tests
    tst_power_sysfs_backlight.cpp
    support/sysfs_backlight_fixture.h
)
target_link_libraries(
    qindaqt_power_sysfs_backlight_tests
    PRIVATE QindaQt::PowerService Qt6::Core Qt6::Test
)
target_compile_definitions(
    qindaqt_power_sysfs_backlight_tests
    PRIVATE QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_sysfs_backlight_tests)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/scratch")
add_test(
    NAME qindaqt.power-service-sysfs-backlight
    COMMAND qindaqt_power_sysfs_backlight_tests
)
set_tests_properties(
    qindaqt.power-service-sysfs-backlight
    PROPERTIES LABELS "service;power" TIMEOUT 30
)

qt_add_executable(
    qindaqt_power_backlight_writer_seam_tests
    tst_power_backlight_writer_seam.cpp
    support/sysfs_backlight_fixture.h
)
target_link_libraries(
    qindaqt_power_backlight_writer_seam_tests
    PRIVATE QindaQt::PowerService Qt6::Core Qt6::Test
)
target_compile_definitions(
    qindaqt_power_backlight_writer_seam_tests
    PRIVATE QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_backlight_writer_seam_tests)
add_test(
    NAME qindaqt.power-service-backlight-writer-seam
    COMMAND qindaqt_power_backlight_writer_seam_tests
)
set_tests_properties(
    qindaqt.power-service-backlight-writer-seam
    PROPERTIES LABELS "service;power" TIMEOUT 30
)

qt_add_executable(
    qindaqt_power_logind_backlight_writer_tests
    tst_power_logind_backlight_writer.cpp
    support/fake_logind_backlight_service.cpp
    support/fake_logind_backlight_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_logind_backlight_writer_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_logind_backlight_writer_tests)
add_test(
    NAME qindaqt.power-service-logind-backlight-writer
    COMMAND qindaqt_power_logind_backlight_writer_tests
)
set_tests_properties(
    qindaqt.power-service-logind-backlight-writer
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 30
)

qt_add_executable(
    qindaqt_power_internal_backlight_apply_tests
    tst_power_internal_backlight_apply.cpp
    support/fake_upower_service.cpp
    support/fake_upower_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_internal_backlight_apply_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_power_internal_backlight_apply_tests
    PRIVATE QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_internal_backlight_apply_tests)
add_test(
    NAME qindaqt.power-service-internal-backlight-apply
    COMMAND qindaqt_power_internal_backlight_apply_tests
)
set_tests_properties(
    qindaqt.power-service-internal-backlight-apply
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

qt_add_executable(
    qindaqt_power_upstream_composition_tests
    tst_power_upstream_composition.cpp
)
target_link_libraries(
    qindaqt_power_upstream_composition_tests
    PRIVATE QindaQt::PowerService Qt6::Core Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_upstream_composition_tests)
add_test(
    NAME qindaqt.power-service-upstream-composition
    COMMAND qindaqt_power_upstream_composition_tests
)
set_tests_properties(
    qindaqt.power-service-upstream-composition
    PROPERTIES LABELS "service;power" TIMEOUT 20
)

qt_add_executable(
    qindaqt_power_upower_adapter_tests
    tst_power_upower_adapter.cpp
    support/fake_power_collaborators.h
    support/fake_upower_service.cpp
    support/fake_upower_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_upower_adapter_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_power_upower_adapter_tests
    PRIVATE QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_upower_adapter_tests)
add_test(
    NAME qindaqt.power-service-upower-adapter
    COMMAND qindaqt_power_upower_adapter_tests
)
set_tests_properties(
    qindaqt.power-service-upower-adapter
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

qt_add_executable(
    qindaqt_power_upower_startup_tests
    tst_power_upower_startup.cpp
    support/fake_power_collaborators.h
    support/fake_upower_service.cpp
    support/fake_upower_service.h
    support/upower_activation_bus.h
)
target_link_libraries(
    qindaqt_power_upower_startup_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_power_upower_startup_tests
    PRIVATE QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_upower_startup_tests)
add_test(
    NAME qindaqt.power-service-upower-startup
    COMMAND qindaqt_power_upower_startup_tests
)
set_tests_properties(
    qindaqt.power-service-upower-startup
    PROPERTIES LABELS "service;power;dbus;activation" TIMEOUT 45 RUN_SERIAL TRUE
)

qt_add_executable(
    qindaqt_power_profiles_adapter_tests
    tst_power_profiles_adapter.cpp
    support/fake_power_collaborators.h
    support/fake_ppd_service.cpp
    support/fake_ppd_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_profiles_adapter_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_profiles_adapter_tests)
add_test(
    NAME qindaqt.power-service-profiles-adapter
    COMMAND qindaqt_power_profiles_adapter_tests
)
set_tests_properties(
    qindaqt.power-service-profiles-adapter
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

qt_add_executable(
    qindaqt_power_logind_adapter_tests
    tst_power_logind_adapter.cpp
    support/fake_power_collaborators.h
    support/fake_logind_service.cpp
    support/fake_logind_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_logind_adapter_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_logind_adapter_tests)
add_test(
    NAME qindaqt.power-service-logind-adapter
    COMMAND qindaqt_power_logind_adapter_tests
)
set_tests_properties(
    qindaqt.power-service-logind-adapter
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

qt_add_executable(
    qindaqt_power_logind_actions_tests
    tst_power_logind_actions.cpp
    support/fake_logind_service.cpp
    support/fake_logind_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_logind_actions_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_logind_actions_tests)
add_test(
    NAME qindaqt.power-service-logind-actions
    COMMAND qindaqt_power_logind_actions_tests
)
set_tests_properties(
    qindaqt.power-service-logind-actions
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

find_program(QINDAQT_DBUS_DAEMON_EXECUTABLE_TESTS NAMES dbus-daemon REQUIRED)
qt_add_executable(
    qindaqt_power_production_activation_tests
    tst_power_production_activation.cpp
    support/fake_logind_service.cpp
    support/fake_logind_service.h
    support/fake_ppd_service.cpp
    support/fake_ppd_service.h
    support/fake_upower_service.cpp
    support/fake_upower_service.h
)
target_link_libraries(
    qindaqt_power_production_activation_tests
    PRIVATE QindaQt::PowerClient QindaQt::PowerService Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_power_production_activation_tests
    PRIVATE
        QINDAQT_POWER_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-power-service>"
        QINDAQT_DBUS_DAEMON_EXECUTABLE="${QINDAQT_DBUS_DAEMON_EXECUTABLE_TESTS}"
        QINDAQT_DBUS_SERVICE_FILE="${CMAKE_BINARY_DIR}/src/services/power_service/org.qindaqt.Power1.service"
        QINDAQT_SYSTEMD_UNIT_FILE="${CMAKE_BINARY_DIR}/src/services/power_service/qindaqt-power-service.service"
        QINDAQT_TEST_SCRATCH_DIR="${CMAKE_CURRENT_BINARY_DIR}/scratch"
)
qindaqt_enable_warnings(qindaqt_power_production_activation_tests)
add_dependencies(qindaqt_power_production_activation_tests qindaqt-power-service)
add_test(
    NAME qindaqt.power-service-production-activation
    COMMAND qindaqt_power_production_activation_tests
)
set_tests_properties(
    qindaqt.power-service-production-activation
    PROPERTIES LABELS "service;power;dbus;activation" TIMEOUT 120 RUN_SERIAL TRUE
)

add_test(
    NAME qindaqt.power-service-boundary
    COMMAND
        "${CMAKE_COMMAND}"
        "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_boundary.cmake"
)
set_tests_properties(
    qindaqt.power-service-boundary
    PROPERTIES LABELS "service;power;policy"
)

qt_add_executable(
    qindaqt_power_idle_inhibitor_registry_tests
    tst_power_idle_inhibitor_registry.cpp
    ../../../src/services/power_service/src/idle_inhibitor_registry.cpp
    ../../../src/services/power_service/src/idle_inhibitor_registry_p.h
)
target_link_libraries(
    qindaqt_power_idle_inhibitor_registry_tests
    PRIVATE QindaQt::PowerService Qt6::Core Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_idle_inhibitor_registry_tests)
add_test(
    NAME qindaqt.power-idle-inhibitor-registry
    COMMAND qindaqt_power_idle_inhibitor_registry_tests
)
set_tests_properties(
    qindaqt.power-idle-inhibitor-registry
    PROPERTIES LABELS "service;power" TIMEOUT 20
)

qt_add_executable(qindaqt_source_profile_runtime_tests
    tst_source_profile_runtime.cpp
    support/fake_ppd_service.cpp support/fake_ppd_service.h
    support/fake_upower_service.cpp support/fake_upower_service.h
    support/profile_policy_bus.h support/profile_settings_source.h)
target_link_libraries(qindaqt_source_profile_runtime_tests PRIVATE
    QindaQt::PowerService QindaQt::PowerClient QindaQt::SettingsService Qt6::Test)
target_compile_definitions(qindaqt_source_profile_runtime_tests PRIVATE
    QINDAQT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    QINDAQT_POWER_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-power-service>")
add_dependencies(qindaqt_source_profile_runtime_tests qindaqt-power-service)
qindaqt_enable_warnings(qindaqt_source_profile_runtime_tests)
add_test(NAME qindaqt.power-source-profile-runtime COMMAND qindaqt_source_profile_runtime_tests)
set_tests_properties(qindaqt.power-source-profile-runtime PROPERTIES
    LABELS "service;power;dbus" TIMEOUT 60 RUN_SERIAL TRUE)

qt_add_executable(qindaqt_critical_battery_runtime_tests
    tst_critical_battery_runtime.cpp
    support/critical_runtime_fixture.h support/critical_action_wire.h support/critical_notification_fault.h
    support/fake_upower_service.cpp support/fake_upower_service.h
    support/profile_policy_bus.h support/profile_settings_source.h)
target_link_libraries(qindaqt_critical_battery_runtime_tests PRIVATE
    QindaQt::PowerService QindaQt::PowerClient QindaQt::SettingsService
    QindaQt::NotificationHost Qt6::Test)
target_compile_definitions(qindaqt_critical_battery_runtime_tests PRIVATE
    QINDAQT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    QINDAQT_POWER_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-power-service>")
add_dependencies(qindaqt_critical_battery_runtime_tests qindaqt-power-service)
qindaqt_enable_warnings(qindaqt_critical_battery_runtime_tests)
add_test(NAME qindaqt.power-critical-battery-runtime COMMAND qindaqt_critical_battery_runtime_tests)
set_tests_properties(qindaqt.power-critical-battery-runtime PROPERTIES
    LABELS "service;power;dbus;policy" TIMEOUT 120 RUN_SERIAL TRUE)

# Same actual resident assembly, constructor-only private UID expectation.
# Never installed and never a global production authorization flag.
qt_add_executable(qindaqt_power_lid_private_resident
    "${CMAKE_SOURCE_DIR}/src/services/power_service/app/main.cpp")
target_link_libraries(qindaqt_power_lid_private_resident PRIVATE QindaQt::PowerService QindaQt::ServiceWatchdog)
target_compile_definitions(qindaqt_power_lid_private_resident PRIVATE
    QINDAQT_VERSION="${PROJECT_VERSION}" QINDAQT_PRIVATE_LID_FIXTURE=1)
qindaqt_enable_warnings(qindaqt_power_lid_private_resident)

qt_add_executable(qindaqt_lid_runtime_tests
    tst_lid_runtime.cpp
    support/lid_runtime_fixture.h support/lid_logind_wire.h support/lid_session_wire.h support/lid_user_wire.h
    support/fake_upower_service.cpp support/fake_upower_service.h
    support/fake_logind_service.cpp support/fake_logind_service.h
    support/profile_policy_bus.h)
target_link_libraries(qindaqt_lid_runtime_tests PRIVATE
    QindaQt::PowerService QindaQt::PowerClient QindaQt::SettingsService Qt6::Test)
target_compile_definitions(qindaqt_lid_runtime_tests PRIVATE
    QINDAQT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    QINDAQT_POWER_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-power-service>"
    QINDAQT_LID_PRIVATE_RESIDENT="$<TARGET_FILE:qindaqt_power_lid_private_resident>")
add_dependencies(qindaqt_lid_runtime_tests qindaqt-power-service qindaqt_power_lid_private_resident)
qindaqt_enable_warnings(qindaqt_lid_runtime_tests)
add_test(NAME qindaqt.power-lid-runtime COMMAND qindaqt_lid_runtime_tests)
set_tests_properties(qindaqt.power-lid-runtime PROPERTIES
    LABELS "service;power;dbus;policy" TIMEOUT 60 RUN_SERIAL TRUE)

qt_add_executable(qindaqt_idle_consumer_registration_tests
    tst_idle_consumer_registration.cpp support/private_bus.h support/fake_power_collaborators.h)
target_link_libraries(qindaqt_idle_consumer_registration_tests
    PRIVATE QindaQt::PowerService QindaQt::PowerClient Qt6::Test Qt6::DBus)
qindaqt_enable_warnings(qindaqt_idle_consumer_registration_tests)
add_test(NAME qindaqt.power-idle-consumer-registration
    COMMAND qindaqt_idle_consumer_registration_tests)
set_tests_properties(qindaqt.power-idle-consumer-registration PROPERTIES
    TIMEOUT 30 LABELS "power;idle;dbus;private-fixture")

qt_add_executable(qindaqt_peripheral_service_tests tst_peripheral_service.cpp)
target_link_libraries(qindaqt_peripheral_service_tests PRIVATE QindaQt::PowerService Qt6::Test)
target_include_directories(qindaqt_peripheral_service_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/services/power_service/src/adapters")
add_test(NAME qindaqt.peripheral-service COMMAND qindaqt_peripheral_service_tests)
set_tests_properties(qindaqt.peripheral-service PROPERTIES LABELS "power;peripheral" TIMEOUT 30)

qt_add_executable(
    qindaqt_power_upower_refresh_tests
    tst_power_upower_refresh.cpp
    support/fake_power_collaborators.h
    support/fake_upower_service.cpp
    support/fake_upower_service.h
    support/private_bus.h
)
target_link_libraries(
    qindaqt_power_upower_refresh_tests
    PRIVATE QindaQt::PowerService Qt6::DBus Qt6::Test
)
qindaqt_enable_warnings(qindaqt_power_upower_refresh_tests)
add_test(
    NAME qindaqt.power-service-upower-refresh
    COMMAND qindaqt_power_upower_refresh_tests
)
set_tests_properties(
    qindaqt.power-service-upower-refresh
    PROPERTIES LABELS "service;power;dbus" TIMEOUT 60
)

# SPDX-License-Identifier: GPL-3.0-or-later
find_program(DBUS_DAEMON_EXECUTABLE dbus-daemon REQUIRED)

qt_add_executable(qindaqt_settings_repository_tests tst_settings_repository.cpp)
target_link_libraries(qindaqt_settings_repository_tests PRIVATE
    QindaQt::SettingsService QindaQt::NotificationPresentationPolicy Qt6::Test)
target_compile_definitions(qindaqt_settings_repository_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_settings_repository_tests)
add_test(NAME qindaqt.settings-repository COMMAND qindaqt_settings_repository_tests)

qt_add_executable(qindaqt_settings_service_lifecycle_tests tst_settings_service_lifecycle.cpp)
target_link_libraries(qindaqt_settings_service_lifecycle_tests PRIVATE QindaQt::SettingsService Qt6::Test Qt6::DBus)
target_compile_definitions(
    qindaqt_settings_service_lifecycle_tests
    PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}" QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}"
)
qindaqt_enable_warnings(qindaqt_settings_service_lifecycle_tests)
add_test(NAME qindaqt.settings-service-lifecycle COMMAND qindaqt_settings_service_lifecycle_tests)

qt_add_executable(
    qindaqt_settings_service_process_lifecycle_tests
    tst_settings_service_process_lifecycle.cpp
)
target_link_libraries(
    qindaqt_settings_service_process_lifecycle_tests
    PRIVATE QindaQt::SettingsProtocol Qt6::Core Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_settings_service_process_lifecycle_tests
    PRIVATE
        QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}"
        QINDAQT_SETTINGS_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-settings-service>"
        QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
add_dependencies(qindaqt_settings_service_process_lifecycle_tests qindaqt-settings-service)
qindaqt_enable_warnings(qindaqt_settings_service_process_lifecycle_tests)
add_test(
    NAME qindaqt.settings-service-process-lifecycle
    COMMAND qindaqt_settings_service_process_lifecycle_tests
)

# ADR-0445: the real process ends with a failure status when its bus is lost.
qt_add_executable(
    qindaqt_settings_service_bus_loss_status_tests
    tst_settings_service_bus_loss_status.cpp
)
target_link_libraries(
    qindaqt_settings_service_bus_loss_status_tests
    PRIVATE Qt6::Core Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_settings_service_bus_loss_status_tests
    PRIVATE
        QINDAQT_DBUS_DAEMON_EXECUTABLE="${DBUS_DAEMON_EXECUTABLE}"
        QINDAQT_SETTINGS_SERVICE_EXECUTABLE="$<TARGET_FILE:qindaqt-settings-service>"
        QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
add_dependencies(qindaqt_settings_service_bus_loss_status_tests qindaqt-settings-service)
qindaqt_enable_warnings(qindaqt_settings_service_bus_loss_status_tests)
add_test(
    NAME qindaqt.settings-service-bus-loss-status
    COMMAND qindaqt_settings_service_bus_loss_status_tests
)
set_tests_properties(qindaqt.settings-service-bus-loss-status PROPERTIES
    TIMEOUT 60 LABELS "service;settings;dbus")

qt_add_executable(qindaqt_powerdevil_import_tests tst_powerdevil_import.cpp)
target_link_libraries(qindaqt_powerdevil_import_tests PRIVATE
    QindaQt::PowerPolicy QindaQt::SettingsService Qt6::Test)
target_compile_definitions(qindaqt_powerdevil_import_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_powerdevil_import_tests)
add_test(NAME qindaqt.powerdevil-import COMMAND qindaqt_powerdevil_import_tests)

qt_add_executable(qindaqt_lock_preferences_import_tests tst_lock_preferences_import.cpp)
target_link_libraries(qindaqt_lock_preferences_import_tests PRIVATE
    QindaQt::LockPreferences QindaQt::SettingsService Qt6::Test)
target_compile_definitions(qindaqt_lock_preferences_import_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_lock_preferences_import_tests)
add_test(NAME qindaqt.lock-preferences-import COMMAND qindaqt_lock_preferences_import_tests)

qt_add_executable(qindaqt_lock_preferences_provider_tests tst_lock_preferences_provider.cpp)
target_link_libraries(qindaqt_lock_preferences_provider_tests PRIVATE QindaQt::LockPreferences Qt6::Test)
qindaqt_enable_warnings(qindaqt_lock_preferences_provider_tests)
add_test(NAME qindaqt.lock-preferences-provider COMMAND qindaqt_lock_preferences_provider_tests)

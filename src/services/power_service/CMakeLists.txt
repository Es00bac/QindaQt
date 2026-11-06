# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt6 6.11 REQUIRED COMPONENTS Core DBus)

qt_add_library(qindaqt_power_service STATIC)
add_library(QindaQt::PowerService ALIAS qindaqt_power_service)

target_sources(
    qindaqt_power_service
    PRIVATE
        src/lid_policy.cpp
        src/adapters/logind_lid_authority.cpp
        src/critical_battery_policy.cpp
        src/adapters/critical_notification_adapter.cpp
        src/source_profile_policy.cpp
        src/adapters/native_profile_authority.cpp
        src/power_service_assembly.cpp
        src/power_service_assembly_p.h
        src/power_service_coordinator.cpp
        src/peripheral_service.cpp
        src/peripheral_service_object.cpp
        src/power_service_object.cpp
        src/power_service_object_p.h
        src/idle_consumer_authority.cpp
        src/idle_consumer_authority_p.h
        src/power_idle_consumer_registration.cpp
        src/idle_inhibitor_registry.cpp
        src/idle_inhibitor_registry_p.h
        src/power_service_operations.cpp
        src/resident_power_service.cpp
        src/unavailable_power_collaborators.cpp
        src/adapters/logind_action_authority.cpp
        src/adapters/logind_backlight_writer.cpp
        src/adapters/logind_session_collaborator.cpp
        src/adapters/power_profiles_collaborator.cpp
        src/adapters/power_profiles_operations.cpp
        src/adapters/production_battery_collaborator.cpp
        src/adapters/sysfs_backlight_source.cpp
        src/adapters/upower_battery_collaborator.cpp
        src/adapters/peripheral_decoder.cpp
        src/adapters/peripheral_decoder_p.h
        src/adapters/upower_device_decoder.cpp
        src/adapters/upower_device_decoder_p.h
        src/adapters/upstream_composition.cpp
        src/adapters/upstream_dbus_util.cpp
        src/adapters/upstream_dbus_util.h
        src/adapters/upstream_identity.cpp
        src/adapters/upstream_identity.h
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/services/power_service/lid_policy.h
            include/qindaqt/services/power_service/lid_handling_authority.h
            include/qindaqt/services/power_service/adapters/logind_lid_authority.h
            include/qindaqt/services/power_service/critical_battery_policy.h
            include/qindaqt/services/power_service/critical_notification.h
            include/qindaqt/services/power_service/adapters/critical_notification_adapter.h
            include/qindaqt/services/power_service/source_profile_policy.h
            include/qindaqt/services/power_service/adapters/native_profile_authority.h
            include/qindaqt/services/power_service/power_collaborators.h
            include/qindaqt/services/power_service/power_service_coordinator.h
            include/qindaqt/services/power_service/resident_power_service.h
            include/qindaqt/services/power_service/unavailable_power_collaborators.h
            include/qindaqt/services/power_service/adapters/backlight_writer.h
            include/qindaqt/services/power_service/adapters/logind_action_authority.h
            include/qindaqt/services/power_service/adapters/logind_backlight_writer.h
            include/qindaqt/services/power_service/adapters/logind_session_collaborator.h
            include/qindaqt/services/power_service/adapters/power_profiles_collaborator.h
            include/qindaqt/services/power_service/adapters/production_battery_collaborator.h
            include/qindaqt/services/power_service/adapters/sysfs_backlight_source.h
            include/qindaqt/services/power_service/adapters/upower_battery_collaborator.h
            include/qindaqt/services/power_service/adapters/upstream_composition.h
)
# AGENT-GUARD: LidPolicy and CriticalBatteryPolicy take SessionActionsClient in
# their public constructors, so every target that builds them (app/main.cpp,
# the private lid resident) needs this module's include directory. Linked
# PRIVATE, the compiler fell back to an installed, older
# session_actions_client.h and the resident ran with a mismatched class layout
# (ADR-0388).
target_link_libraries(
    qindaqt_power_service
    PUBLIC QindaQt::PowerProtocol QindaQt::SettingsClient QindaQt::SessionActions
        Qt6::Core Qt6::DBus
)
target_compile_features(qindaqt_power_service PUBLIC cxx_std_20)
target_compile_definitions(qindaqt_power_service PRIVATE QT_NO_KEYWORDS)
set_target_properties(qindaqt_power_service PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_power_service)

install(
    TARGETS qindaqt_power_service
    EXPORT QindaQtTargets
    FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

qt_add_executable(qindaqt-power-service app/main.cpp)
target_link_libraries(
    qindaqt-power-service PRIVATE QindaQt::PowerService QindaQt::ServiceWatchdog Qt6::Core Qt6::DBus
)
target_compile_definitions(
    qindaqt-power-service PRIVATE QINDAQT_VERSION="${PROJECT_VERSION}"
)
set_target_properties(qindaqt-power-service PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt-power-service)

# Coherent package cutover knob: development and ordinary builds remain off.
# Manager packaging must select this together with the reviewed fork adapter.
option(QINDAQT_NATIVE_POWER_EXCLUSIVE "Compose native power and retire owned PowerDevil" OFF)
set(QINDAQT_POWER_POLICY_ARGUMENTS "")
if(QINDAQT_NATIVE_POWER_EXCLUSIVE)
    set(QINDAQT_POWER_POLICY_ARGUMENTS "--profile-policy=native-exclusive --critical-policy=native-exclusive --lid-policy=native-exclusive --idle-policy=native-exclusive")
endif()

configure_file(
    data/org.qindaqt.Power1.service.in
    "${CMAKE_CURRENT_BINARY_DIR}/org.qindaqt.Power1.service"
    @ONLY
)
configure_file(
    data/qindaqt-power-service.service.in
    "${CMAKE_CURRENT_BINARY_DIR}/qindaqt-power-service.service"
    @ONLY
)

install(TARGETS qindaqt-power-service RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/org.qindaqt.Power1.service"
    DESTINATION "${KDE_INSTALL_DBUSSERVICEDIR}"
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/qindaqt-power-service.service"
    DESTINATION "${KDE_INSTALL_SYSTEMDUSERUNITDIR}"
)
install(
    FILES data/org.qindaqt.Power1.xml
    DESTINATION "${CMAKE_INSTALL_DATADIR}/dbus-1/interfaces"
)

# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_library(qindaqt_session_supervisor_support STATIC)
add_library(QindaQt::SessionSupervisorSupport ALIAS qindaqt_session_supervisor_support)
target_sources(
    qindaqt_session_supervisor_support
    PRIVATE
        src/activation_environment.cpp
        src/activation_environment.h
        src/direct_parent_process.cpp
        src/keyring_session_lifetime.cpp
        src/keyring_session_lifetime.h
        src/portal_session_lifetime.cpp
        src/portal_session_lifetime.h
        src/first_launch_welcome.cpp
        src/first_launch_welcome.h
        src/session_optional_child.cpp
        src/polkit_agent_selection.cpp
        src/replaced_activation_owner.cpp
        src/replaced_activation_owner.h
        src/resident_service_refresh.cpp
        src/resident_service_refresh.h
        src/resident_unit_staleness.cpp
        src/resident_unit_staleness.h
        src/session_activation_policy.cpp
        src/session_activation_policy.h
        src/systemd_manager_port.cpp
        src/systemd_manager_port.h
        src/supervised_process_launcher.cpp
        src/tokenized_process_launcher.cpp
        src/session_process_diagnostics.cpp
        src/session_process_supervisor.cpp
        src/shell_liveness.cpp
        src/shell_liveness.h
        src/shell_liveness_monitor.cpp
        src/shell_liveness_monitor.h
        src/session_autostart_runner.cpp
        src/session_autostart_runner.h
        src/session_service.cpp
        src/native_lock_composition.cpp
        src/native_sleep_composition.cpp
        src/native_power_composition.cpp
        src/native_power_composition.h
        src/native_sleep_composition.h
        src/native_lock_composition.h
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/session_supervisor/direct_parent_process.h
            include/qindaqt/session_supervisor/session_optional_child.h
            include/qindaqt/session_supervisor/polkit_agent_selection.h
            include/qindaqt/session_supervisor/supervised_process_launcher.h
            include/qindaqt/session_supervisor/tokenized_process_launcher.h
            include/qindaqt/session_supervisor/session_process_supervisor.h
            include/qindaqt/session_supervisor/session_service.h
            include/qindaqt/session_supervisor/shell_liveness_policy.h
)
# sd-bus reaches the systemd user manager's private control endpoint, which
# is not a message bus and never answers Hello (see systemd_manager_port.h).
find_package(PkgConfig REQUIRED)
pkg_check_modules(libsystemd REQUIRED IMPORTED_TARGET libsystemd)

target_link_libraries(
    qindaqt_session_supervisor_support
    PUBLIC QindaQt::DisplayPower QindaQt::NotificationPresentationProtocol QindaQt::RecoveryBackoff QindaQt::SessionAutostart Qt6::Core Qt6::DBus QindaQt::IdlePolicy QindaQt::DesktopControls QindaQt::NativeSleep QindaQt::NativeLockRuntime QindaQt::NativeLockService QindaQt::SessionLockState QindaQt::CompositorAttachment QindaQt::IdleObservation QindaQt::LockPreferences QindaQt::PowerClient QindaQt::SettingsClient
    PRIVATE PkgConfig::libsystemd QindaQt::CompositorNames
)
target_compile_features(qindaqt_session_supervisor_support PUBLIC cxx_std_20)
set_target_properties(
    qindaqt_session_supervisor_support PROPERTIES CXX_EXTENSIONS OFF
)
# ADR-0290: the sole candidate defaultPolkitAgentCandidates() offers, built
# from the same KDE_INSTALL_FULL_LIBEXECDIR src/apps/polkit_agent installs
# to. See the AGENT-CONTRACT in polkit_agent_selection.h.
target_compile_definitions(
    qindaqt_session_supervisor_support
    PRIVATE
        QINDAQT_POWER_SERVICE_INSTALL_PATH="${KDE_INSTALL_FULL_BINDIR}/qindaqt-power-service"
        QINDAQT_POLKIT_AGENT_INSTALL_PATH="${KDE_INSTALL_FULL_LIBEXECDIR}/qindaqt-polkit-agent"
)
qindaqt_enable_warnings(qindaqt_session_supervisor_support)

qt_add_executable(qindaqt-session app/main.cpp)
target_link_libraries(
    qindaqt-session
    PRIVATE
        QindaQt::SessionSupervisorSupport
        QindaQt::NativeSleep QindaQt::NativeLockRuntime
        QindaQt::NativeLockService
        QindaQt::RecoveryBackoff
        QindaQt::SessionLockState
        QindaQt::CompositorAttachment
        QindaQt::IdleObservation
        QindaQt::LockPreferences
        QindaQt::PowerClient
        QindaQt::SettingsClient
        QindaQt::WindowManagementBridge
        QindaQt::CompositorNames
        Qt6::Core
        Qt6::DBus
)
get_filename_component(QINDAQT_PORTAL_LIBEXEC_ABSOLUTE "${KDE_INSTALL_LIBEXECDIR}" ABSOLUTE BASE_DIR "${CMAKE_INSTALL_PREFIX}")
file(RELATIVE_PATH QINDAQT_PORTAL_RELATIVE_PATH "${CMAKE_INSTALL_FULL_BINDIR}" "${QINDAQT_PORTAL_LIBEXEC_ABSOLUTE}/xdg-desktop-portal-qindaqt")
if(QINDAQT_NATIVE_POWER_EXCLUSIVE)
    set(QINDAQT_NATIVE_POWER_DEFAULT "exclusive")
else()
    set(QINDAQT_NATIVE_POWER_DEFAULT "off")
endif()
target_compile_definitions(qindaqt-session PRIVATE QINDAQT_NATIVE_POWER_DEFAULT="${QINDAQT_NATIVE_POWER_DEFAULT}" QINDAQT_PORTAL_RELATIVE_PATH="${QINDAQT_PORTAL_RELATIVE_PATH}" QINDAQT_KEYRING_INSTALL_PATH="${CMAKE_INSTALL_FULL_BINDIR}/qindaqt-keyring" QINDAQT_VERSION="${PROJECT_VERSION}")
set_target_properties(qindaqt-session PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt-session)

install(
    TARGETS qindaqt_session_supervisor_support
    EXPORT QindaQtTargets
    FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
install(TARGETS qindaqt-session RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(
    FILES org.qindaqt.Session1.xml
    DESTINATION "${CMAKE_INSTALL_DATADIR}/dbus-1/interfaces"
)

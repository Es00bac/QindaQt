# SPDX-License-Identifier: GPL-3.0-or-later

# Keyring lock indicator (docs/wiki/shell/keyring-applet.md, ADR-0467 "Top-bar
# indicator"): the pure projection, the controller over a fake KeyringClient,
# the compiled QML module offscreen with keyboard-only interaction, the Secret
# Service adapter against a fake service on a private dbus-daemon, and the
# source boundary probe.

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg DBus Test)
find_program(QINDAQT_KEYRING_APPLET_DBUS_DAEMON NAMES dbus-daemon)

function(qindaqt_add_keyring_applet_test target source test_name labels)
    # AGENT-NOTE: the fake client is a Q_OBJECT header; listing it here is
    # what makes AUTOMOC generate its vtable.
    qt_add_executable(${target} ${source} keyring_applet_test_support.h)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${target} PRIVATE ${ARGN} Qt6::Test)
    qindaqt_enable_warnings(${target})
    add_test(NAME ${test_name} COMMAND ${target})
    set_tests_properties(${test_name} PROPERTIES LABELS "${labels}")
endfunction()

qindaqt_add_keyring_applet_test(
    qindaqt_keyring_applet_presentation_tests tst_keyring_applet_presentation.cpp
    qindaqt.keyring-applet-presentation "shell;keyring;pure"
    QindaQt::ShellKeyringApplet)
qindaqt_add_keyring_applet_test(
    qindaqt_keyring_applet_controller_tests tst_keyring_applet_controller.cpp
    qindaqt.keyring-applet-controller "shell;keyring;runtime"
    QindaQt::ShellKeyringAppletRuntime)

qindaqt_add_keyring_applet_test(
    qindaqt_keyring_applet_qml_tests tst_keyring_applet_qml.cpp
    qindaqt.keyring-applet-offscreen "shell;keyring;runtime;offscreen;accessibility"
    QindaQt::ShellKeyringAppletRuntime
    qindaqt_shell_keyring_applet_runtimeplugin
    QindaQt::ShellIcons
    qindaqt_shell_iconsplugin
    QindaQt::TokensQml
    qindaqt_themes
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick)
target_compile_definitions(
    qindaqt_keyring_applet_qml_tests
    PRIVATE
        QINDAQT_KEYRING_APPLET_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
        QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
        QINDAQT_DESKTOP_CONTROLS_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
        QINDAQT_KEYRING_APPLET_ICON_FIXTURE_ROOT="${CMAKE_CURRENT_BINARY_DIR}/icon-resolution"
)
target_include_directories(qindaqt_keyring_applet_qml_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/shell/desktop_controls")
add_dependencies(qindaqt_keyring_applet_qml_tests qindaqt_tokens_qmlplugin
                 qindaqt_controls_qmlplugin)
qt_import_qml_plugins(qindaqt_keyring_applet_qml_tests)
# AGENT-NOTE: QML warnings are failures here, as for every Settings QML row.
set_tests_properties(
    qindaqt.keyring-applet-offscreen
    PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

# The Secret Service adapter against a fake service on a private bus. The row
# skips (exit 77 semantics via QSKIP) when no dbus-daemon is installed.
if(QINDAQT_KEYRING_APPLET_DBUS_DAEMON)
    qt_add_executable(qindaqt_keyring_applet_secret_service_tests
                      tst_secret_service_keyring_client.cpp fake_secret_service.h)
    target_include_directories(qindaqt_keyring_applet_secret_service_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(
        qindaqt_keyring_applet_secret_service_tests
        PRIVATE QINDAQT_DBUS_DAEMON_EXECUTABLE="${QINDAQT_KEYRING_APPLET_DBUS_DAEMON}")
    target_link_libraries(
        qindaqt_keyring_applet_secret_service_tests
        PRIVATE QindaQt::ShellKeyringAppletSecretService Qt6::DBus Qt6::Test)
    qindaqt_enable_warnings(qindaqt_keyring_applet_secret_service_tests)
    add_test(NAME qindaqt.keyring-applet-secret-service
             COMMAND qindaqt_keyring_applet_secret_service_tests)
    set_tests_properties(qindaqt.keyring-applet-secret-service
                         PROPERTIES LABELS "shell;keyring;runtime;dbus")
endif()

add_test(
    NAME qindaqt.keyring-applet-boundary
    COMMAND
        "${CMAKE_COMMAND}"
        "-DSOURCE_ROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_boundary.cmake"
)
set_tests_properties(
    qindaqt.keyring-applet-boundary
    PROPERTIES LABELS "shell;keyring;pure;policy;hostile"
)

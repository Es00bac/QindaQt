# SPDX-License-Identifier: GPL-3.0-or-later

# Keyring lock indicator (ADR-0467 "Top-bar indicator",
# docs/wiki/shell/keyring-applet.md). Three targets, one direction of
# dependency:
#
#   qindaqt_shell_keyring_applet                 pure projection + client seam
#   qindaqt_shell_keyring_applet_runtime         controller + compiled QML
#   qindaqt_shell_keyring_applet_secret_service  Secret Service D-Bus adapter
#
# Shell composition (src/shell/runtime/keyringappletcomposition) is the only
# place that links the adapter to the runtime.
qt_add_library(qindaqt_shell_keyring_applet STATIC)
add_library(QindaQt::ShellKeyringApplet ALIAS qindaqt_shell_keyring_applet)

target_sources(
    qindaqt_shell_keyring_applet
    PRIVATE
        src/keyring_applet_presentation.cpp
        src/keyring_client.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/shell/keyring_applet/keyring_applet_presentation.h
            include/qindaqt/shell/keyring_applet/keyring_applet_types.h
            include/qindaqt/shell/keyring_applet/keyring_client.h
)
target_link_libraries(qindaqt_shell_keyring_applet PUBLIC Qt6::Core)
target_compile_features(qindaqt_shell_keyring_applet PUBLIC cxx_std_20)
set_target_properties(qindaqt_shell_keyring_applet PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_shell_keyring_applet)

find_package(Qt6 6.11 REQUIRED COMPONENTS Qml Quick QuickControls2 Svg DBus)

qt_add_library(qindaqt_shell_keyring_applet_runtime STATIC)
add_library(QindaQt::ShellKeyringAppletRuntime ALIAS
            qindaqt_shell_keyring_applet_runtime)
target_sources(
    qindaqt_shell_keyring_applet_runtime
    PRIVATE
        src/keyring_applet_controller.cpp
        src/keyring_applet_controller.h
)
qt_add_qml_module(
    qindaqt_shell_keyring_applet_runtime
    URI QindaQt.Shell.KeyringApplet
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/QindaQt/Shell/KeyringApplet"
    QML_FILES
        qml/KeyringApplet.qml
    DEPENDENCIES
        TARGET qindaqt_shell_icons
)
target_include_directories(
    qindaqt_shell_keyring_applet_runtime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
# AGENT-CONTRACT: the runtime sees only the KeyringClient seam. It must never
# link QtDBus or the Secret Service adapter; shell composition owns both
# (keyringappletcomposition).
target_link_libraries(
    qindaqt_shell_keyring_applet_runtime
    PUBLIC
        QindaQt::ShellKeyringApplet
        QindaQt::ShellIcons
        Qt6::Core
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)
target_compile_features(qindaqt_shell_keyring_applet_runtime PUBLIC cxx_std_20)
set_target_properties(qindaqt_shell_keyring_applet_runtime
                      PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_shell_keyring_applet_runtime)

# The compiled module imports QindaQt.Controls; that module must be built
# before qmlcachegen runs (Bluetooth applet precedent).
add_dependencies(qindaqt_shell_keyring_applet_runtime qindaqt_controls_qmlplugin)

# The Secret Service transport. Static, no QML, and nothing links it but
# shell composition and its own test.
qt_add_library(qindaqt_shell_keyring_applet_secret_service STATIC)
add_library(QindaQt::ShellKeyringAppletSecretService ALIAS
            qindaqt_shell_keyring_applet_secret_service)
target_sources(
    qindaqt_shell_keyring_applet_secret_service
    PRIVATE
        src/secret_service_keyring_client.cpp
        src/secret_service_keyring_client.h
        src/secret_service_operation.cpp
        src/secret_service_operation.h
        src/secret_service_status_reader.cpp
        src/secret_service_status_reader.h
        src/secret_service_wire.cpp
        src/secret_service_wire.h
)
target_include_directories(
    qindaqt_shell_keyring_applet_secret_service PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(
    qindaqt_shell_keyring_applet_secret_service
    PUBLIC QindaQt::ShellKeyringApplet Qt6::Core Qt6::DBus
)
target_compile_features(qindaqt_shell_keyring_applet_secret_service PUBLIC cxx_std_20)
set_target_properties(qindaqt_shell_keyring_applet_secret_service
                      PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_shell_keyring_applet_secret_service)

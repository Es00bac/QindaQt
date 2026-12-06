# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt6 6.11 REQUIRED COMPONENTS Core DBus Gui Test Quick QuickTest)

# 1. Model unit tests (pure projection)
qt_add_executable(
    qindaqt_status_notifier_applet_model_tests
    tst_status_notifier_applet_model.cpp
)
target_link_libraries(
    qindaqt_status_notifier_applet_model_tests
    PRIVATE
        QindaQt::ShellStatusNotifierApplet
        QindaQt::StatusNotifier
        Qt6::Core
        Qt6::Test
)
qindaqt_enable_warnings(qindaqt_status_notifier_applet_model_tests)
add_test(
    NAME qindaqt.status-notifier-applet-model
    COMMAND qindaqt_status_notifier_applet_model_tests
)
set_tests_properties(
    qindaqt.status-notifier-applet-model
    PROPERTIES LABELS "shell;status-notifier"
)

# 2. Controller unit tests (scripted seam)
qt_add_executable(
    qindaqt_status_notifier_applet_controller_tests
    tst_status_notifier_applet_controller.cpp
    status_notifier_applet_test_fakes.h
)
target_link_libraries(
    qindaqt_status_notifier_applet_controller_tests
    PRIVATE
        QindaQt::ShellStatusNotifierAppletRuntime
        QindaQt::StatusNotifierIcon
        Qt6::Core
        Qt6::Gui
        Qt6::Test
)
qindaqt_enable_warnings(qindaqt_status_notifier_applet_controller_tests)
add_test(
    NAME qindaqt.status-notifier-applet-controller
    COMMAND qindaqt_status_notifier_applet_controller_tests
)
set_tests_properties(
    qindaqt.status-notifier-applet-controller
    PROPERTIES LABELS "shell;status-notifier"
)

qt_add_executable(qindaqt_status_notifier_applet_menu_tests
    tst_status_notifier_applet_menu.cpp status_notifier_applet_test_fakes.h)
target_link_libraries(qindaqt_status_notifier_applet_menu_tests PRIVATE
    QindaQt::ShellStatusNotifierAppletRuntime QindaQt::StatusNotifierIcon Qt6::Test)
qindaqt_enable_warnings(qindaqt_status_notifier_applet_menu_tests)
add_test(NAME qindaqt.status-notifier-applet-menu-controller
         COMMAND qindaqt_status_notifier_applet_menu_tests)
set_tests_properties(qindaqt.status-notifier-applet-menu-controller PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    LABELS "shell;status-notifier")

# 3. Adapter tests: real registry + monitor + watcher composition over a
# private session bus (never the host bus).
qt_add_executable(
    qindaqt_status_notifier_applet_adapter_tests
    tst_status_notifier_applet_adapter.cpp
    ../status_notifier_fake_item_test_support.h
    ../status_notifier_private_bus_test_support.h
)
target_include_directories(
    qindaqt_status_notifier_applet_adapter_tests
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/.."
)
target_link_libraries(
    qindaqt_status_notifier_applet_adapter_tests
    PRIVATE
        QindaQt::ShellStatusNotifierAppletRuntime
        QindaQt::StatusNotifierHost QindaQt::StatusNotifierWatcher
        Qt6::Core
        Qt6::DBus
        Qt6::Gui
        Qt6::Test
)
qindaqt_enable_warnings(qindaqt_status_notifier_applet_adapter_tests)
add_test(
    NAME qindaqt.status-notifier-applet-adapter
    COMMAND qindaqt_status_notifier_applet_adapter_tests
)
set_tests_properties(
    qindaqt.status-notifier-applet-adapter
    PROPERTIES LABELS "shell;status-notifier"
)

# 3b. Production composition tests: the real StatusNotifierAppletComposition
# (watcher service + monitor adapter + controller) over a private session bus
# with the scripted fake item, plus the explicit read-denial negative control.
qt_add_executable(
    qindaqt_status_notifier_applet_composition_private_bus_tests
    tst_status_notifier_applet_composition_private_bus.cpp
    "${PROJECT_SOURCE_DIR}/src/shell/runtime/statusnotifierappletcomposition.cpp"
    "${PROJECT_SOURCE_DIR}/src/shell/runtime/statusnotifierappletcomposition.h"
    ../status_notifier_fake_item_test_support.h
    ../status_notifier_private_bus_test_support.h
    ../status_notifier_strict_item_test_support.h
)
target_include_directories(
    qindaqt_status_notifier_applet_composition_private_bus_tests
    PRIVATE
        "${PROJECT_SOURCE_DIR}/src/shell/runtime"
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
)
target_link_libraries(
    qindaqt_status_notifier_applet_composition_private_bus_tests
    PRIVATE
        QindaQt::AppletRuntime
        QindaQt::ShellStatusNotifierAppletRuntime
        QindaQt::StatusNotifierHost QindaQt::StatusNotifierWatcher
        Qt6::Core
        Qt6::DBus
        Qt6::Gui
        Qt6::Test
)
target_compile_definitions(
    qindaqt_status_notifier_applet_composition_private_bus_tests
    PRIVATE
        QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
        QINDAQT_TEST_SCRATCH="${CMAKE_CURRENT_BINARY_DIR}/composition-scratch"
)
qindaqt_enable_warnings(
    qindaqt_status_notifier_applet_composition_private_bus_tests
)
add_test(
    NAME qindaqt.status-notifier-applet-composition-private-bus
    COMMAND qindaqt_status_notifier_applet_composition_private_bus_tests
)
set_tests_properties(
    qindaqt.status-notifier-applet-composition-private-bus
    PROPERTIES
        LABELS "shell;status-notifier;dbus;private-bus;negative-control"
        TIMEOUT 60
        ENVIRONMENT_MODIFICATION
            "DBUS_SESSION_BUS_ADDRESS=unset:;DISPLAY=unset:;WAYLAND_DISPLAY=unset:"
)

# AGENT-GUARD: every QML row runs through the compiled harness executable
# whose build pulls these prerequisites, so a focused build of the declared
# test targets can never leave QML plugins unbuilt (a bare qmltestrunner row
# has no executable prerequisite at all).
#
# AGENT-GUARD: guarded on the desktop-controls runtime plugin, because two of
# these DEPENDS only exist when QINDAQT_BUILD_SHELL is on. Unguarded, a
# -DQINDAQT_BUILD_SHELL=OFF -DBUILD_TESTING=ON configure succeeded and then
# ninja refused to build ANYTHING with
#   'tests/shell/status_notifier/applet/qindaqt_shell_desktop_controls_runtimeplugin',
#   needed by ... qml_test_prerequisites, missing and no known rule to make it
# - a whole-tree build failure from a target nothing had asked for. The rows
# that use these prerequisites are already behind `if(TARGET qindaqt-shell)`
# further down; this target was the one thing outside it.
if(TARGET qindaqt_shell_desktop_controls_runtimeplugin)
    add_custom_target(
        qindaqt_status_notifier_applet_qml_test_prerequisites
        DEPENDS
            qindaqt_shell_status_notifier_applet_runtimeplugin
            qindaqt_shell_desktop_controls_runtimeplugin
            QindaQt::ShellIcons
            qindaqt_shell_iconsplugin
            qindaqt_controls_qmlplugin
            qindaqt_tokens_qmlplugin
    )
endif()

# 4. QML rows through the theme-published compiled harness. The applet's QML
# consumes QST-1 tokens that exist only after a theme is published; the
# harness publishes qinda-light before any test, giving the rows real layout
# for genuine pointer-event delivery and warning-free token evaluation. These
# rows run under QT_FATAL_WARNINGS=1: standalone rendering must be
# warning-clean.
qt_add_executable(qindaqt_status_notifier_applet_qml_tests qml_interactive_main.cpp)
target_link_libraries(
    qindaqt_status_notifier_applet_qml_tests
    PRIVATE
        qindaqt_controls_test_support
        QindaQt::ShellStatusNotifierAppletRuntime
        qindaqt_shell_status_notifier_applet_runtimeplugin
        Qt6::Core
        Qt6::Quick
        Qt6::QuickTest
        Qt6::Test
)
target_compile_features(qindaqt_status_notifier_applet_qml_tests PRIVATE cxx_std_20)
set_target_properties(qindaqt_status_notifier_applet_qml_tests PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_status_notifier_applet_qml_tests)
qt_import_qml_plugins(qindaqt_status_notifier_applet_qml_tests)
# The prerequisites target exists only where the shell's runtime plugins do;
# see the guard on its declaration above.
if(TARGET qindaqt_status_notifier_applet_qml_test_prerequisites)
    add_dependencies(
        qindaqt_status_notifier_applet_qml_tests
        qindaqt_status_notifier_applet_qml_test_prerequisites
    )
endif()

function(qindaqt_add_status_notifier_applet_qml_test test_name test_input)
    add_test(
        NAME ${test_name}
        COMMAND qindaqt_status_notifier_applet_qml_tests -input "${test_input}"
    )
    set_tests_properties(
        ${test_name}
        PROPERTIES
            LABELS "offscreen"
            ENVIRONMENT
                "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/qml"
            TIMEOUT 300
    )
endfunction()

qindaqt_add_status_notifier_applet_qml_test(
    qindaqt.status-notifier-applet-qml-offscreen
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_StatusNotifierApplet.qml"
)
qindaqt_add_status_notifier_applet_qml_test(
    qindaqt.status-notifier-applet-qml-keyboard-offscreen
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_StatusNotifierAppletKeyboard.qml"
)
qindaqt_add_status_notifier_applet_qml_test(
    qindaqt.status-notifier-applet-qml-accessibility-offscreen
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_StatusNotifierAppletAccessibility.qml"
)

qindaqt_add_status_notifier_applet_qml_test(
    qindaqt.status-notifier-applet-menus-offscreen
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_StatusNotifierMenus.qml"
)

# Production dispatcher rows: the real source PanelAppletRow/AppletChip/
# BuiltinAppletContent chain hosting the compiled module, under fatal warnings
# with the host display and bus variables unset. The harness must link every
# hosted applet runtime because BuiltinAppletContent.qml imports them all;
# configurations without the production shell do not define these rows
# (Clipboard harness precedent).
if(TARGET qindaqt-shell)
    target_link_libraries(
        qindaqt_status_notifier_applet_qml_tests
        PRIVATE
            QindaQt::ShellAudioAppletRuntime
            QindaQt::ShellBluetoothAppletRuntime
            QindaQt::ShellSmartLightsAppletRuntime
            QindaQt::ShellLinkAppletRuntime
            QindaQt::ShellKeyringAppletRuntime
            QindaQt::ShellNetworkAppletRuntime
            QindaQt::ShellAgentUsageAppletRuntime
            QindaQt::ShellFirewallAppletRuntime
            QindaQt::ShellVoiceAppletRuntime
            QindaQt::ShellClipboardAppletRuntime
            QindaQt::ShellLauncherQml
            QindaQt::ShellPowerAppletRuntime
            QindaQt::ShellTaskListApplet
            QindaQt::ShellDesktopControlsRuntime
            QindaQt::GlobalMenuQml
            qindaqt_shell_audio_applet_runtimeplugin
            qindaqt_shell_bluetooth_applet_runtimeplugin
            qindaqt_shell_smart_lights_applet_runtimeplugin
            qindaqt_shell_link_applet_runtimeplugin
            qindaqt_shell_keyring_applet_runtimeplugin
            qindaqt_shell_network_applet_runtimeplugin
            qindaqt_shell_agent_usage_applet_runtimeplugin
            qindaqt_shell_firewall_applet_runtimeplugin
            qindaqt_shell_voice_applet_runtimeplugin
            qindaqt_shell_clipboard_applet_runtimeplugin
            qindaqt_shell_obs_applet_runtimeplugin
            qindaqt_shell_gather_overview_uiplugin
            qindaqt_shell_power_applet_runtimeplugin
            qindaqt_shell_task_list_appletplugin
            qindaqt_shell_desktop_controls_runtimeplugin
    )
    add_dependencies(
        qindaqt_status_notifier_applet_qml_tests
        qindaqt_shell_launcher_qmlplugin
        qindaqt_global_menu_qmlplugin
        qindaqt_shell_task_list_appletplugin
        qindaqt_shell_desktop_controls_runtimeplugin
    )

    qindaqt_add_status_notifier_applet_qml_test(
        qindaqt.status-notifier-applet-production-panel-keyboard-offscreen
        "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_StatusNotifierProductionPanelKeyboard.qml"
    )
    set_tests_properties(
        qindaqt.status-notifier-applet-production-panel-keyboard-offscreen
        PROPERTIES
            ENVIRONMENT
                "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/qml"
            ENVIRONMENT_MODIFICATION
                "DBUS_SESSION_BUS_ADDRESS=unset:;DISPLAY=unset:;WAYLAND_DISPLAY=unset:;XDG_RUNTIME_DIR=set:${CMAKE_CURRENT_BINARY_DIR}/isolated-runtime"
    )
endif()

# 5. Boundary and source policy test
add_test(
    NAME qindaqt.status-notifier-applet-boundary-policy
    COMMAND
        "${CMAKE_COMMAND}"
        "-DQINDAQT_STATUS_NOTIFIER_APPLET_SOURCE_DIR=${CMAKE_SOURCE_DIR}/src/shell/status_notifier/applet"
        "-DQINDAQT_STATUS_NOTIFIER_COMPOSITION_SOURCE_DIR=${CMAKE_SOURCE_DIR}/src/shell/runtime"
        "-DQINDAQT_STATUS_NOTIFIER_APPLET_POISON_DIRECTORY=${CMAKE_BINARY_DIR}/tests/status_notifier_applet_poison_probe"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_status_notifier_applet_boundary.cmake"
)

# 6. Installed component consumer/probe: validates the
# StatusNotifierAppletRuntime install rules end-to-end (public boundary,
# archives, QML module, plugin, manifest) from a fresh staged prefix,
# including the relocated-consumer RPATH truth.
add_test(
    NAME qindaqt.status-notifier-applet-installed-package
    COMMAND
        "${CMAKE_COMMAND}"
        "-DQINDAQT_CMAKE=${CMAKE_COMMAND}"
        "-DQINDAQT_BUILD_DIRECTORY=${CMAKE_BINARY_DIR}"
        "-DQINDAQT_SOURCE_DIRECTORY=${CMAKE_SOURCE_DIR}"
        "-DQINDAQT_INSTALL_PREFIX=${CMAKE_CURRENT_BINARY_DIR}/installed-status-notifier-applet-stage"
        "-DQINDAQT_INSTALL_INCLUDEDIR=${CMAKE_INSTALL_INCLUDEDIR}"
        "-DQINDAQT_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}"
        "-DQINDAQT_QML_INSTALL_DIR=${QT6_INSTALL_QML}"
        "-DQINDAQT_INSTALL_DATADIR=${CMAKE_INSTALL_DATADIR}"
        "-DQINDAQT_CONFIGURATION=$<CONFIG>"
        "-DQINDAQT_CONTROLS_MODULE_DIRECTORY=${CMAKE_BINARY_DIR}/qml/QindaQt/Controls"
        "-DQINDAQT_TOKENS_MODULE_DIRECTORY=${CMAKE_BINARY_DIR}/qml/QindaQt/Tokens"
        "-DQINDAQT_CONTROLS_LIBRARY=$<TARGET_FILE:qindaqt_controls_qml>"
        "-DQINDAQT_TOKENS_LIBRARY=$<TARGET_FILE:qindaqt_tokens_qml>"
        "-DQINDAQT_STATUS_NOTIFIER_LIBRARY=$<TARGET_FILE:qindaqt_status_notifier>"
        "-DQINDAQT_STATUS_NOTIFIER_ITEM_CLIENT_LIBRARY=$<TARGET_FILE:qindaqt_status_notifier_item_client>"
        "-DQINDAQT_DBUSMENU_LIBRARY=$<TARGET_FILE:qindaqt_global_menu_dbusmenu>"
        "-DQINDAQT_MENU_PROTOCOL_LIBRARY=$<TARGET_FILE:qindaqt_global_menu_protocol>"
        "-DQINDAQT_STATUS_NOTIFIER_ICON_LIBRARY=$<TARGET_FILE:qindaqt_status_notifier_icon>"
        "-DQINDAQT_THEMES_LIBRARY=$<TARGET_FILE:qindaqt_themes>"
        "-DQINDAQT_DESIGN_TOKENS_LIBRARY=$<TARGET_FILE:qindaqt_design_tokens>"
        "-DQINDAQT_STATUS_NOTIFIER_INCLUDE_DIR=${CMAKE_SOURCE_DIR}/src/shell/status_notifier/include"
        "-DQINDAQT_STATUS_NOTIFIER_ITEM_CLIENT_INCLUDE_DIR=${CMAKE_SOURCE_DIR}/src/shell/status_notifier/item_client/include"
        "-DQINDAQT_STATUS_NOTIFIER_ICON_INCLUDE_DIR=${CMAKE_SOURCE_DIR}/src/shell/status_notifier/icon/include"
        "-DQINDAQT_THEMES_INCLUDE_DIR=${CMAKE_SOURCE_DIR}/src/themes/include"
        "-DQINDAQT_DESIGN_TOKENS_INCLUDE_DIR=${CMAKE_SOURCE_DIR}/src/design_tokens/include"
        "-DQINDAQT_THEME_FILE=${CMAKE_SOURCE_DIR}/data/themes/qinda-light.json"
        "-DQINDAQT_CONSUMER_SOURCE_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}/installed_consumer"
        "-DQINDAQT_CONSUMER_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/installed_cpp_consumer.cpp"
        "-DQINDAQT_QT6_DIR=${Qt6_DIR}"
        "-DQINDAQT_GENERATOR=${CMAKE_GENERATOR}"
        "-DQINDAQT_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
        "-DQINDAQT_STATIC_LIBRARY_SUFFIX=${CMAKE_STATIC_LIBRARY_SUFFIX}"
        "-DQINDAQT_SHARED_LIBRARY_SUFFIX=${CMAKE_SHARED_LIBRARY_SUFFIX}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_installed_status_notifier_applet.cmake"
)
set_tests_properties(
    qindaqt.status-notifier-applet-installed-package
    PROPERTIES LABELS "package" RUN_SERIAL TRUE TIMEOUT 300
)

# 7. Shell-bearing component proof: the StatusNotifierAppletRuntime stage
# carries the live shell, manifest/profile/theme/policy inputs, and the
# complete generated StatusNotifier QML module; the staged shell must resolve
# the applet under source poison with ambient loader/display/bus variables
# cleared.
add_test(
    NAME qindaqt.status-notifier-applet-runtime-installed-package
    COMMAND
        "${CMAKE_COMMAND}"
        "-DQINDAQT_CMAKE=${CMAKE_COMMAND}"
        "-DQINDAQT_BUILD_ROOT=${CMAKE_BINARY_DIR}"
        "-DQINDAQT_STAGE=${CMAKE_CURRENT_BINARY_DIR}/installed-status-notifier-runtime"
        "-DQINDAQT_INSTALL_BINDIR=${CMAKE_INSTALL_BINDIR}"
        "-DQINDAQT_INSTALL_DATADIR=${CMAKE_INSTALL_DATADIR}"
        "-DQINDAQT_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}"
        "-DQINDAQT_INSTALL_QMLDIR=${QT6_INSTALL_QML}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_installed_status_notifier_runtime.cmake"
)
set_tests_properties(
    qindaqt.status-notifier-applet-runtime-installed-package
    PROPERTIES LABELS "shell;status-notifier;installed;poison" RUN_SERIAL TRUE TIMEOUT 90
)

# Private native interaction probe. The runner provisions its own compositor;
# never synthesize input against the user's session.
qt_add_executable(qindaqt_tray_native_probe tray_native_probe.cpp
    ../status_notifier_fake_item_test_support.h ../status_notifier_private_bus_test_support.h)
target_include_directories(qindaqt_tray_native_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(qindaqt_tray_native_probe PRIVATE
    QindaQt::ShellStatusNotifierAppletRuntime qindaqt_shell_status_notifier_applet_runtimeplugin
    QindaQt::StatusNotifierHost QindaQt::StatusNotifierWatcher QindaQt::GlobalMenuDbusMenu QindaQt::TokensQml
    qindaqt_themes qindaqt_shell_iconsplugin Qt6::Test Qt6::Quick)
target_compile_definitions(qindaqt_tray_native_probe PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}" QINDAQT_TRAY_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml")
add_dependencies(qindaqt_tray_native_probe qindaqt_controls_qmlplugin
    qindaqt_tokens_qmlplugin qindaqt_shell_iconsplugin)
qindaqt_enable_warnings(qindaqt_tray_native_probe)
qt_import_qml_plugins(qindaqt_tray_native_probe)
add_test(NAME qindaqt.status-notifier-applet-menu-integration-offscreen
         COMMAND qindaqt_tray_native_probe)
set_tests_properties(qindaqt.status-notifier-applet-menu-integration-offscreen PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QPA_PLATFORMTHEME=generic;QINDAQT_TRAY_CAPTURE_DIR=${CMAKE_CURRENT_BINARY_DIR}/tray-offscreen-proof;QML_IMPORT_PATH=${CMAKE_BINARY_DIR}/qml;QT_FATAL_WARNINGS=1"
    ENVIRONMENT_MODIFICATION "DBUS_SESSION_BUS_ADDRESS=unset:;DISPLAY=unset:;WAYLAND_DISPLAY=unset:"
    TIMEOUT 60 LABELS "shell;status-notifier;private-bus;offscreen")

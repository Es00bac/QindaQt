# SPDX-License-Identifier: GPL-3.0-or-later

# AGENT-GUARD: Use Qt's imported runner target. A bare `qmltestrunner` resolves
# to Qt 5 on mixed-Qt distributions and cannot load this Qt 6 module.
find_package(Qt6 REQUIRED COMPONENTS QuickTest)

# The production-panel row imports every built-in applet eagerly. Give those
# unrelated modules their shared doubles while deliberately leaving
# GlobalMenu absent so this row resolves the real compiled implementation.
set(global_menu_panel_imports "${CMAKE_CURRENT_BINARY_DIR}/panel-imports")
file(REMOVE_RECURSE "${global_menu_panel_imports}/QindaQt")
file(COPY "${PROJECT_SOURCE_DIR}/tests/shell/qml/imports/QindaQt"
     DESTINATION "${global_menu_panel_imports}")
file(REMOVE_RECURSE
     "${global_menu_panel_imports}/QindaQt/Shell/GlobalMenu")

# AGENT-CONTRACT: every row below imports the *compiled* GlobalMenu module from
# the build tree. This fixture proves that module is actually there, so a row
# can no longer pass against the installed one (see
# verify_build_tree_module.cmake).
add_test(
    NAME qindaqt.global-menu-qml-build-tree-module
    COMMAND
        "${CMAKE_COMMAND}"
        -DMODULE_DIR=${CMAKE_BINARY_DIR}/qml/QindaQt/Shell/GlobalMenu
        -DPLUGIN_FILE=$<TARGET_FILE:qindaqt_global_menu_qmlplugin>
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_build_tree_module.cmake"
)
set_tests_properties(
    qindaqt.global-menu-qml-build-tree-module
    PROPERTIES FIXTURES_SETUP qindaqt_global_menu_build_tree_module
)

add_test(
    NAME qindaqt.global-menu-native-width-qml-offscreen
    COMMAND $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuNativeWidth.qml"
)
set_tests_properties(qindaqt.global-menu-native-width-qml-offscreen PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
    FIXTURES_REQUIRED qindaqt_global_menu_build_tree_module
)

add_test(
    NAME qindaqt.global-menu-applet-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuApplet.qml"
)
set_tests_properties(
    qindaqt.global-menu-applet-qml-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-applet-qml-overflow-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuAppletOverflow.qml"
)
set_tests_properties(
    qindaqt.global-menu-applet-qml-overflow-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-applet-qml-vertical-boundary-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuAppletVerticalBoundary.qml"
)
set_tests_properties(
    qindaqt.global-menu-applet-qml-vertical-boundary-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-native-switch-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuNativeSwitch.qml"
)
set_tests_properties(
    qindaqt.global-menu-native-switch-qml-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-applet-qml-accessibility-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuAppletAccessibility.qml"
)
set_tests_properties(
    qindaqt.global-menu-applet-qml-accessibility-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-native-submenu-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuNativeSubmenu.qml"
)
set_tests_properties(
    qindaqt.global-menu-native-submenu-qml-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

add_test(
    NAME qindaqt.global-menu-popup-placement-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuPopupPlacement.qml"
)
set_tests_properties(
    qindaqt.global-menu-popup-placement-qml-offscreen
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
)

# Reuses the same production-panel double set as the keyboard row below: the
# panel host imports every built-in applet module eagerly, so only
# GlobalMenu is removed from the shared doubles, leaving this row to resolve
# the real compiled global-menu implementation.
add_test(
    NAME qindaqt.global-menu-panel-hit-targets-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -import "${global_menu_panel_imports}"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_PanelHitTargets.qml"
)
set_tests_properties(
    qindaqt.global-menu-panel-hit-targets-qml-offscreen
    PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
        LABELS "shell;global-menu;desktop-controls;runtime;offscreen;hit-targets"
)

add_test(
    NAME qindaqt.global-menu-production-panel-keyboard-qml-offscreen
    COMMAND
        $<TARGET_FILE:Qt6::qmltestrunner>
        -import "${CMAKE_BINARY_DIR}/qml"
        -import "${global_menu_panel_imports}"
        -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_GlobalMenuProductionPanelKeyboard.qml"
)
set_tests_properties(
    qindaqt.global-menu-production-panel-keyboard-qml-offscreen
    PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1"
        LABELS "shell;global-menu;runtime;offscreen;keyboard;hostile"
)

# The compiled-module rows fail closed when the plugin is unbuilt.
set_tests_properties(
    qindaqt.global-menu-applet-qml-accessibility-offscreen
    qindaqt.global-menu-applet-qml-offscreen
    qindaqt.global-menu-applet-qml-overflow-offscreen
    qindaqt.global-menu-applet-qml-vertical-boundary-offscreen
    qindaqt.global-menu-native-submenu-qml-offscreen
    qindaqt.global-menu-native-switch-qml-offscreen
    qindaqt.global-menu-panel-hit-targets-qml-offscreen
    qindaqt.global-menu-popup-placement-qml-offscreen
    qindaqt.global-menu-production-panel-keyboard-qml-offscreen
    PROPERTIES FIXTURES_REQUIRED qindaqt_global_menu_build_tree_module
)

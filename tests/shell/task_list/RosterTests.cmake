# SPDX-License-Identifier: GPL-3.0-or-later

# Roster presentation tests (ADR-0455), included from CMakeLists.txt; uses
# its qindaqt_add_task_list_applet_test and task_list_boundary_source_root.

# Roster presentation (ADR-0455): plate geometry, states, intents and keyboard
# against a QML fake of the controller facade; also writes the review pictures
# when QINDAQT_REVIEW_DIR is set.
qindaqt_add_task_list_applet_test(
    qindaqt_task_list_roster_qml_tests
    tst_task_list_roster_qml.cpp
    qindaqt.task-list-roster-qml
    "shell;task-list;offscreen;accessibility"
    task_list_roster_test_fixture.h
)
target_link_libraries(
    qindaqt_task_list_roster_qml_tests
    PRIVATE
        QindaQt::TokensQml
        qindaqt_shell_task_list_appletplugin
        QindaQt::ShellIcons
        qindaqt_shell_iconsplugin
        qindaqt_themes
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
)
target_compile_definitions(
    qindaqt_task_list_roster_qml_tests
    PRIVATE
        QINDAQT_TASK_LIST_APPLET_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
        QINDAQT_SOURCE_DIR="${task_list_boundary_source_root}"
)
add_dependencies(
    qindaqt_task_list_roster_qml_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_shell_iconsplugin
)
qt_import_qml_plugins(qindaqt_task_list_roster_qml_tests)
set_tests_properties(
    qindaqt.task-list-roster-qml
    PROPERTIES
        ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/qml"
        TIMEOUT 300
)

# Roster input (clicks, intents, keyboard): same fixture header, own failure mode.
qindaqt_add_task_list_applet_test(
    qindaqt_task_list_roster_input_qml_tests
    tst_task_list_roster_input_qml.cpp
    qindaqt.task-list-roster-input-qml
    "shell;task-list;offscreen;accessibility"
    task_list_roster_test_fixture.h
)
target_link_libraries(
    qindaqt_task_list_roster_input_qml_tests
    PRIVATE
        QindaQt::TokensQml
        qindaqt_shell_task_list_appletplugin
        QindaQt::ShellIcons
        qindaqt_shell_iconsplugin
        qindaqt_themes
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
)
target_compile_definitions(
    qindaqt_task_list_roster_input_qml_tests
    PRIVATE
        QINDAQT_TASK_LIST_APPLET_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
        QINDAQT_SOURCE_DIR="${task_list_boundary_source_root}"
)
add_dependencies(
    qindaqt_task_list_roster_input_qml_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_shell_iconsplugin
)
qt_import_qml_plugins(qindaqt_task_list_roster_input_qml_tests)
set_tests_properties(
    qindaqt.task-list-roster-input-qml
    PROPERTIES
        ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/qml"
        TIMEOUT 300
)

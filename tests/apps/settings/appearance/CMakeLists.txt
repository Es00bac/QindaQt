# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(qindaqt_appearance_values_tests tst_appearance_values.cpp)
target_compile_definitions(
    qindaqt_appearance_values_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(
    qindaqt_appearance_values_tests
    PRIVATE qindaqt_settings_appearance qindaqt_settings Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_values_tests)
add_test(NAME qindaqt.appearance-values COMMAND qindaqt_appearance_values_tests)

qt_add_executable(qindaqt_appearance_preview_tests tst_appearance_preview.cpp)
target_compile_definitions(
    qindaqt_appearance_preview_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(
    qindaqt_appearance_preview_tests
    PRIVATE qindaqt_settings_appearance Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_preview_tests)
add_test(NAME qindaqt.appearance-preview
         COMMAND qindaqt_appearance_preview_tests)

qt_add_executable(qindaqt_window_decoration_controller_tests
                  tst_window_decoration_controller.cpp)
target_link_libraries(
    qindaqt_window_decoration_controller_tests
    PRIVATE qindaqt_settings_appearance Qt6::Test
)
qindaqt_enable_warnings(qindaqt_window_decoration_controller_tests)
add_test(NAME qindaqt.appearance-window-decoration-controller
         COMMAND qindaqt_window_decoration_controller_tests)

qt_add_executable(qindaqt_window_decoration_page_tests
                  tst_window_decoration_page.cpp stub_appearance_model.h)
target_compile_definitions(
    qindaqt_window_decoration_page_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_APPEARANCE_TEST_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
)
target_link_libraries(
    qindaqt_window_decoration_page_tests
    PRIVATE qindaqt_settings_appearance QindaQt::TokensQml QindaQt::ShellIcons
            qindaqt_shell_iconsplugin Qt6::Quick Qt6::QuickControls2 Qt6::Widgets
            Qt6::Test
)
qindaqt_enable_warnings(qindaqt_window_decoration_page_tests)
add_dependencies(
    qindaqt_window_decoration_page_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_settings_appearance_qmlplugin
    qindaqt_shell_iconsplugin
)
add_test(NAME qindaqt.appearance-window-decoration-page
         COMMAND qindaqt_window_decoration_page_tests)
set_tests_properties(
    qindaqt.appearance-window-decoration-page PROPERTIES
    LABELS "offscreen;accessibility"
    ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1"
)

qt_add_executable(qindaqt_appearance_model_tests
                  tst_appearance_settings_model.cpp
                  tst_appearance_settings_model_adversarial.cpp
                  tst_appearance_wallpaper_choices_model.cpp)
target_compile_definitions(
    qindaqt_appearance_model_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(
    qindaqt_appearance_model_tests
    PRIVATE qindaqt_settings_appearance Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_model_tests)
add_test(NAME qindaqt.appearance-settings-model
         COMMAND qindaqt_appearance_model_tests)

qt_add_executable(qindaqt_appearance_monospace_catalog_tests
                  tst_appearance_monospace_catalog.cpp)
target_compile_definitions(
    qindaqt_appearance_monospace_catalog_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(
    qindaqt_appearance_monospace_catalog_tests
    PRIVATE qindaqt_settings_appearance Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_monospace_catalog_tests)
add_test(NAME qindaqt.appearance-monospace-catalog
         COMMAND qindaqt_appearance_monospace_catalog_tests)
set_tests_properties(
    qindaqt.appearance-monospace-catalog PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(qindaqt_appearance_monospace_page_tests
                  tst_appearance_monospace_page.cpp stub_appearance_model.h)
target_compile_definitions(
    qindaqt_appearance_monospace_page_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_APPEARANCE_TEST_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
)
target_link_libraries(
    qindaqt_appearance_monospace_page_tests
    PRIVATE qindaqt_settings_appearance QindaQt::TokensQml QindaQt::ShellIcons
            qindaqt_shell_iconsplugin Qt6::Quick Qt6::QuickControls2 Qt6::Widgets
            Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_monospace_page_tests)
add_dependencies(
    qindaqt_appearance_monospace_page_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_settings_appearance_qmlplugin
    qindaqt_shell_iconsplugin
)
add_test(NAME qindaqt.appearance-monospace-page
         COMMAND qindaqt_appearance_monospace_page_tests)
set_tests_properties(
    qindaqt.appearance-monospace-page PROPERTIES
    LABELS "offscreen;accessibility"
    ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1"
)

qt_add_executable(qindaqt_appearance_page_tests
                  tst_appearance_page.cpp stub_appearance_model.h)
target_compile_definitions(
    qindaqt_appearance_page_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_APPEARANCE_TEST_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
)
target_link_libraries(
    qindaqt_appearance_page_tests
    PRIVATE qindaqt_settings_appearance QindaQt::TokensQml QindaQt::ShellIcons
            qindaqt_shell_iconsplugin Qt6::Quick Qt6::QuickControls2 Qt6::Widgets
            Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_page_tests)
# AGENT-CONTRACT: The page imports QindaQt.Tokens/Controls/SettingsApp.
# Appearance through the generated build-tree QML directories, so the module
# plugins must exist before the offscreen scene loads.
add_dependencies(
    qindaqt_appearance_page_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_settings_appearance_qmlplugin
    qindaqt_shell_iconsplugin
)
add_test(NAME qindaqt.appearance-page
         COMMAND qindaqt_appearance_page_tests)
set_tests_properties(
    qindaqt.appearance-page PROPERTIES
    LABELS "offscreen;accessibility"
    ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1"
)

# ADR-0286: the Wallpaper destination's display/desktop scope picker.
qt_add_executable(qindaqt_appearance_wallpaper_scopes_page_tests
                  tst_appearance_wallpaper_scopes_page.cpp stub_appearance_model.h)
target_compile_definitions(
    qindaqt_appearance_wallpaper_scopes_page_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_APPEARANCE_TEST_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
)
target_link_libraries(
    qindaqt_appearance_wallpaper_scopes_page_tests
    PRIVATE qindaqt_settings_appearance QindaQt::TokensQml QindaQt::ShellIcons
            qindaqt_shell_iconsplugin Qt6::Quick Qt6::QuickControls2 Qt6::Widgets
            Qt6::Test
)
qindaqt_enable_warnings(qindaqt_appearance_wallpaper_scopes_page_tests)
add_dependencies(
    qindaqt_appearance_wallpaper_scopes_page_tests
    qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin
    qindaqt_settings_appearance_qmlplugin
    qindaqt_shell_iconsplugin
)
add_test(NAME qindaqt.appearance-wallpaper-scopes-page
         COMMAND qindaqt_appearance_wallpaper_scopes_page_tests)
set_tests_properties(
    qindaqt.appearance-wallpaper-scopes-page PROPERTIES
    LABELS "offscreen;accessibility"
    ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1"
)

qt_add_executable(qindaqt_user_wallpaper_catalog_tests tst_user_wallpaper_catalog.cpp)
target_link_libraries(qindaqt_user_wallpaper_catalog_tests
    PRIVATE qindaqt_settings_appearance Qt6::Test)
qindaqt_enable_warnings(qindaqt_user_wallpaper_catalog_tests)
add_test(NAME qindaqt.appearance-user-wallpaper-catalog
    COMMAND qindaqt_user_wallpaper_catalog_tests)

qt_add_executable(qindaqt_appearance_window_silhouette_tests tst_appearance_window_silhouette.cpp)
target_include_directories(qindaqt_appearance_window_silhouette_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/src/apps/settings/appearance/include")
target_link_libraries(qindaqt_appearance_window_silhouette_tests PRIVATE
    qindaqt_settings_appearance_qml QindaQt::DecorationPainter Qt6::Widgets Qt6::Quick Qt6::Test)
qindaqt_enable_warnings(qindaqt_appearance_window_silhouette_tests)
add_test(NAME qindaqt.appearance-window-silhouette COMMAND qindaqt_appearance_window_silhouette_tests)
set_tests_properties(qindaqt.appearance-window-silhouette PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QPA_PLATFORMTHEME=generic")

qt_add_executable(qindaqt_theme_workbench_tests tst_theme_workbench.cpp)
target_link_libraries(qindaqt_theme_workbench_tests PRIVATE qindaqt_settings_appearance Qt6::Quick Qt6::Test)
target_compile_definitions(qindaqt_theme_workbench_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}" QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml")
add_dependencies(qindaqt_theme_workbench_tests qindaqt_tokens_qmlplugin qindaqt_controls_qmlplugin qindaqt_settings_appearance_qmlplugin)
qindaqt_enable_warnings(qindaqt_theme_workbench_tests)
add_test(NAME qindaqt.theme-workbench COMMAND qindaqt_theme_workbench_tests)
set_tests_properties(qindaqt.theme-workbench PROPERTIES TIMEOUT 30 LABELS "appearance;settings;offscreen"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")

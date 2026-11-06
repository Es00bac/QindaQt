# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(qindaqt_power_settings_model_tests
    tst_power_settings_model.cpp power_settings_test_support.h)
target_link_libraries(qindaqt_power_settings_model_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_settings_model_tests)
add_test(NAME qindaqt.settings-power-model
    COMMAND qindaqt_power_settings_model_tests)
set_tests_properties(qindaqt.settings-power-model PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model")

qt_add_executable(qindaqt_power_lid_presence_tests
    tst_power_lid_presence.cpp power_settings_test_support.h)
target_link_libraries(qindaqt_power_lid_presence_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_lid_presence_tests)
add_test(NAME qindaqt.settings-power-lid-presence
    COMMAND qindaqt_power_lid_presence_tests)
set_tests_properties(qindaqt.settings-power-lid-presence PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model;lid")

qt_add_executable(qindaqt_idle_display_settings_tests
    tst_idle_display_settings.cpp)
target_link_libraries(qindaqt_idle_display_settings_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_idle_display_settings_tests)
add_test(NAME qindaqt.settings-idle-display-model
    COMMAND qindaqt_idle_display_settings_tests)
set_tests_properties(qindaqt.settings-idle-display-model PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    LABELS "settings;power;idle-display")

qt_add_executable(qindaqt_source_idle_display_settings_tests
    tst_source_idle_display_settings.cpp power_settings_test_support.h)
target_link_libraries(qindaqt_source_idle_display_settings_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_source_idle_display_settings_tests)
add_test(NAME qindaqt.settings-source-idle-display-model
    COMMAND qindaqt_source_idle_display_settings_tests)
set_tests_properties(qindaqt.settings-source-idle-display-model PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model;idle-display")

qt_add_executable(qindaqt_power_settings_slider_tests
    tst_power_settings_slider.cpp power_settings_test_support.h)
target_link_libraries(qindaqt_power_settings_slider_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_settings_slider_tests)
add_test(NAME qindaqt.settings-power-slider-admission-debounce
    COMMAND qindaqt_power_settings_slider_tests)
set_tests_properties(qindaqt.settings-power-slider-admission-debounce PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model;debounce")

qt_add_executable(qindaqt_power_external_brightness_tests
    tst_power_external_brightness.cpp external_brightness_test_support.h
    "${PROJECT_SOURCE_DIR}/tests/services/display_client/support/fake_display_transport.h")
target_include_directories(qindaqt_power_external_brightness_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/services/display_client/support")
target_link_libraries(qindaqt_power_external_brightness_tests
    PRIVATE qindaqt_settings_power QindaQt::DisplayClient Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_external_brightness_tests)
add_test(NAME qindaqt.settings-power-external-brightness
    COMMAND qindaqt_power_external_brightness_tests)
set_tests_properties(qindaqt.settings-power-external-brightness PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model;brightness;display")

qt_add_executable(qindaqt_power_route_composition_tests
    tst_power_route_composition.cpp)
target_include_directories(qindaqt_power_route_composition_tests
    PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_power_route_composition_tests
    PRIVATE qindaqt_settings_power_backend_qml qindaqt_settings_power
    Qt6::Qml Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_route_composition_tests)
add_test(NAME qindaqt.settings-power-composition
    COMMAND qindaqt_power_route_composition_tests)
set_tests_properties(qindaqt.settings-power-composition PROPERTIES
    ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent;QT_FATAL_WARNINGS=1"
    LABELS "settings;power;composition")

qt_add_executable(qindaqt_power_internal_brightness_tests
    tst_power_internal_brightness.cpp power_settings_test_support.h)
target_link_libraries(qindaqt_power_internal_brightness_tests
    PRIVATE qindaqt_settings_power Qt6::Test)
qindaqt_enable_warnings(qindaqt_power_internal_brightness_tests)
add_test(NAME qindaqt.settings-power-internal-brightness
    COMMAND qindaqt_power_internal_brightness_tests)
set_tests_properties(qindaqt.settings-power-internal-brightness PROPERTIES
    ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "settings;power;model;brightness")

qt_add_executable(qindaqt_power_page_tests
    tst_power_page.cpp stub_power_settings_model.h)
target_include_directories(qindaqt_power_page_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_compile_definitions(qindaqt_power_page_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_POWER_PAGE_QML_PATH="${PROJECT_SOURCE_DIR}/src/apps/settings/power/qml/PowerPage.qml")
target_link_libraries(qindaqt_power_page_tests PRIVATE
    qindaqt_settings_power qindaqt_settings_appearance QindaQt::TokensQml
    QindaQt::ShellIcons qindaqt_shell_iconsplugin
    qindaqt_themes Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_dependencies(qindaqt_power_page_tests qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin qindaqt_settings_power_qmlplugin
    qindaqt_shell_icons)
qindaqt_enable_warnings(qindaqt_power_page_tests)
add_test(NAME qindaqt.settings-power-page COMMAND qindaqt_power_page_tests)
set_tests_properties(qindaqt.settings-power-page PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1;QT_FATAL_WARNINGS=1;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "offscreen;settings;power;accessibility")

# The charge meter (plan W2) loads PowerSupplySection.qml on its own, so its
# rows stay out of the page suite, which is already near the size ceiling.
qt_add_executable(qindaqt_power_supply_meter_tests
    tst_power_supply_meter.cpp stub_power_settings_model.h)
target_include_directories(qindaqt_power_supply_meter_tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_compile_definitions(qindaqt_power_supply_meter_tests PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_POWER_SUPPLY_SECTION_QML_PATH="${PROJECT_SOURCE_DIR}/src/apps/settings/power/qml/PowerSupplySection.qml")
target_link_libraries(qindaqt_power_supply_meter_tests PRIVATE
    qindaqt_settings_appearance QindaQt::TokensQml qindaqt_themes
    Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_dependencies(qindaqt_power_supply_meter_tests qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin)
qindaqt_enable_warnings(qindaqt_power_supply_meter_tests)
# Review-only capture of the real page (plan W2 charge meters); built, never
# registered as a test. argv: <themeJson> <outputPng> <width> <height>.
qt_add_executable(qindaqt_settings_power_visual_probe
    visual_probe.cpp stub_power_settings_model.h)
target_include_directories(qindaqt_settings_power_visual_probe PRIVATE "${PROJECT_SOURCE_DIR}")
target_compile_definitions(qindaqt_settings_power_visual_probe PRIVATE
    QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml"
    QINDAQT_POWER_PAGE_QML_PATH="${PROJECT_SOURCE_DIR}/src/apps/settings/power/qml/PowerPage.qml")
target_link_libraries(qindaqt_settings_power_visual_probe PRIVATE
    qindaqt_settings_power qindaqt_settings_appearance QindaQt::TokensQml
    QindaQt::ShellIcons qindaqt_shell_iconsplugin
    qindaqt_themes Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_dependencies(qindaqt_settings_power_visual_probe qindaqt_tokens_qmlplugin
    qindaqt_controls_qmlplugin qindaqt_settings_power_qmlplugin qindaqt_shell_icons)
qindaqt_enable_warnings(qindaqt_settings_power_visual_probe)

add_test(NAME qindaqt.settings-power-supply-meter
    COMMAND qindaqt_power_supply_meter_tests)
set_tests_properties(qindaqt.settings-power-supply-meter PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1;QT_FATAL_WARNINGS=1;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent"
    LABELS "offscreen;settings;power;accessibility")

add_test(NAME qindaqt.settings-power-boundary
    COMMAND "${CMAKE_COMMAND}" -DSOURCE_ROOT=${PROJECT_SOURCE_DIR}
    -P "${CMAKE_CURRENT_SOURCE_DIR}/check_boundary.cmake")
set_tests_properties(qindaqt.settings-power-boundary PROPERTIES
    LABELS "settings;power;boundary")

add_test(NAME qindaqt.settings-power-boundary-poison
    COMMAND "${CMAKE_COMMAND}"
    -DPOISON_ROOT=${CMAKE_CURRENT_BINARY_DIR}/boundary-poison
    -DCHECK_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/check_boundary.cmake
    -P "${CMAKE_CURRENT_SOURCE_DIR}/check_boundary_negative.cmake")
set_tests_properties(qindaqt.settings-power-boundary-poison PROPERTIES
    LABELS "settings;power;boundary;poison")

add_test(NAME qindaqt.settings-power-installed-route
    COMMAND "${CMAKE_COMMAND}"
    -DBUILD_DIRECTORY=${CMAKE_BINARY_DIR}
    -DINSTALL_PREFIX=${CMAKE_CURRENT_BINARY_DIR}/installed-power-stage
    -DINSTALL_BINDIR=${CMAKE_INSTALL_BINDIR}
    -DINSTALL_DATADIR=${CMAKE_INSTALL_DATADIR}
    -DINSTALL_QMLDIR=${QT6_INSTALL_QML}
    -DSETTINGS_EXECUTABLE_NAME=qindaqt-settings${CMAKE_EXECUTABLE_SUFFIX}
    -DCONFIGURATION=$<CONFIG>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/check_installed_route.cmake")
set_tests_properties(qindaqt.settings-power-installed-route PROPERTIES
    LABELS "offscreen;settings;power;package" RUN_SERIAL TRUE TIMEOUT 45)

qt_add_executable(qindaqt_source_power_settings_tests tst_source_power_settings.cpp power_settings_test_support.h stub_power_settings_model.h
    "${PROJECT_SOURCE_DIR}/tests/support/settings_client_fixture.h")
target_link_libraries(qindaqt_source_power_settings_tests PRIVATE qindaqt_settings_power qindaqt_settings_appearance QindaQt::TokensQml QindaQt::ShellIcons qindaqt_shell_iconsplugin Qt6::Quick Qt6::Test)
add_dependencies(qindaqt_source_power_settings_tests qindaqt_tokens_qmlplugin qindaqt_controls_qmlplugin qindaqt_settings_power_qmlplugin)
target_compile_definitions(qindaqt_source_power_settings_tests PRIVATE QINDAQT_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml")
target_compile_definitions(qindaqt_source_power_settings_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_source_power_settings_tests)
add_test(NAME qindaqt.settings-source-power-rules COMMAND qindaqt_source_power_settings_tests)
set_tests_properties(qindaqt.settings-source-power-rules PROPERTIES LABELS "settings;power;model;offscreen" TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FATAL_WARNINGS=1;DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent;DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")

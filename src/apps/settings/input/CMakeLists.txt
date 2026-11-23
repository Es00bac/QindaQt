# SPDX-License-Identifier: GPL-3.0-or-later

find_package(KF6Config 6.0 REQUIRED CONFIG)
find_package(Qt6 6.11 REQUIRED COMPONENTS Concurrent)

# Domain ports and models. The KWin/kinconfig/kglobalaccel adapters are
# linked in through this target and only constructed by the composition
# root in the backend QML module.
qt_add_library(qindaqt_settings_input STATIC)
target_sources(
    qindaqt_settings_input
    PRIVATE
        evdev_layout_catalog.cpp
        kwin_pointer_device_port.cpp
        keyboard_layouts_model.cpp
        keyboard_settings_model.cpp
        pointer_device_selection.cpp
        pointer_devices_model.cpp
        config_change_announcement.cpp
        qt_keyboard_config_port.cpp
        qt_keyboard_layout_port.cpp
        qt_shortcut_port.cpp
        qt_shortcut_commands.cpp
        shortcuts_model.cpp
        tablet_device_selection.cpp
        tablet_devices_model.cpp
        tablet_placement_model.cpp
        tablet_placement_notes.cpp
        tablet_surface.cpp
        touch_settings_model.cpp
        controllers_model.cpp
        controller_pages_model.cpp
        input_macros_model.cpp
        qt_controller_port.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/apps/settings_input/evdev_layout_catalog.h
            include/qindaqt/apps/settings_input/config_change_announcement.h
            include/qindaqt/apps/settings_input/keyboard_config_port.h
            include/qindaqt/apps/settings_input/keyboard_layout_port.h
            include/qindaqt/apps/settings_input/keyboard_layouts_model.h
            include/qindaqt/apps/settings_input/keyboard_settings_model.h
            include/qindaqt/apps/settings_input/pointer_device_port.h
            include/qindaqt/apps/settings_input/pointer_device_selection.h
            include/qindaqt/apps/settings_input/pointer_devices_model.h
            include/qindaqt/apps/settings_input/shortcut_port.h
            include/qindaqt/apps/settings_input/shortcuts_model.h
            include/qindaqt/apps/settings_input/store_result.h
            include/qindaqt/apps/settings_input/tablet_device_selection.h
            include/qindaqt/apps/settings_input/tablet_devices_model.h
            include/qindaqt/apps/settings_input/tablet_placement_model.h
            include/qindaqt/apps/settings_input/tablet_surface.h
            include/qindaqt/apps/settings_input/touch_settings_model.h
            include/qindaqt/apps/settings_input/controllers_model.h
            include/qindaqt/apps/settings_input/input_macros_model.h
            include/qindaqt/apps/settings_input/controller_port.h
            include/qindaqt/apps/settings_input/json_input_port.h
)
target_link_libraries(
    qindaqt_settings_input
    PUBLIC QindaQt::ShortcutsClient KF6::ConfigCore QindaQt::TabletDevices QindaQt::SettingsClient QindaQt::CompositorNames Qt6::Core Qt6::DBus Qt6::Gui Qt6::Concurrent
           QindaQt::ControllerPolicy
)
target_compile_features(qindaqt_settings_input PUBLIC cxx_std_20)
set_target_properties(
    qindaqt_settings_input PROPERTIES
    CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
)
qindaqt_enable_warnings(qindaqt_settings_input)

# Backend composition singleton. Main.qml imports this module so the
# Settings process constructor (main.cpp) stays out of input composition.
set(QINDAQT_INPUT_SETTINGS_BACKEND_QML_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/qml/QindaQt/SettingsApp/InputBackend")
qt_add_library(qindaqt_settings_input_backend_qml STATIC)
qt_add_qml_module(
    qindaqt_settings_input_backend_qml
    URI QindaQt.SettingsApp.InputBackend
    VERSION 1.0
    CLASS_NAME QindaQtSettingsInputBackendPlugin
    OUTPUT_DIRECTORY
        "${QINDAQT_INPUT_SETTINGS_BACKEND_QML_OUTPUT_DIRECTORY}"
    SOURCES
        input_route_composition.h
        input_route_composition.cpp
)
target_link_libraries(
    qindaqt_settings_input_backend_qml
    PRIVATE qindaqt_settings_input QindaQt::TokensQml
            Qt6::Core Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Quick
)
set_target_properties(qindaqt_settings_input_backend_qml PROPERTIES
    CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
qindaqt_enable_warnings(qindaqt_settings_input_backend_qml)

# Route QML pages.
set(QINDAQT_INPUT_SETTINGS_QML_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/qml/QindaQt/SettingsApp/Input")
set(controller_mapper_qml
    qml/ControllerActionPicker.qml
    qml/ControllerDiagram.qml
    qml/ControllerLayouts.js
    qml/ControllerMapButton.qml
    qml/ControllerVisualMapper.qml
)
qt_add_library(qindaqt_settings_input_qml SHARED)
qt_add_qml_module(
    qindaqt_settings_input_qml
    URI QindaQt.SettingsApp.Input
    VERSION 1.0
    CLASS_NAME QindaQtSettingsInputPlugin
    OUTPUT_DIRECTORY "${QINDAQT_INPUT_SETTINGS_QML_OUTPUT_DIRECTORY}"
    TYPEINFO qindaqt_settings_input.qmltypes
    RESOURCES
        qml/controller-art/dualsense.png
        qml/controller-art/dualshock4.png
        qml/controller-art/legends-gamer-mini.png
        qml/controller-art/logitech-f310.png
        qml/controller-art/snes.png
        qml/controller-art/steam-controller.png
        qml/controller-art/stratus-xl.png
        qml/controller-art/t16000m.png
        qml/controller-art/tflight-stick-x.png
        qml/controller-art/xbox-360.png
        qml/controller-art/xbox-one.png
        qml/controller-art/xbox-series.png
    QML_FILES
        qml/InputKeyboardSection.qml
        qml/InputPage.qml
        qml/InputPointerSection.qml
        qml/InputShortcutRow.qml
        qml/InputShortcutsSection.qml
        qml/InputTabletSection.qml
        qml/InputTouchSection.qml
        qml/InputControllerSection.qml
        ${controller_mapper_qml}
        qml/ControllerBindingEditor.qml
        qml/InputCombinationEditor.qml
        qml/InputEditorDialog.qml
        qml/InputEditorFooter.qml
        qml/InputMacrosSection.qml
        qml/InputMacroEditor.qml
        qml/MacroStepEditor.qml
        qml/ControllerPagesSection.qml
        qml/ControllerPageEditor.qml
        qml/ShortcutCaptureButton.qml
        qml/TabletAreaCanvas.qml
        qml/TabletAreaEditor.qml
        qml/TabletAreaGeometry.js
        qml/TabletCalibrationOverlay.qml
        qml/TabletCalibrationSection.qml
        qml/TabletMapDiagram.qml
        qml/TabletMappingSection.qml
        qml/TabletPadSection.qml
        qml/TabletPressureScribble.qml
        qml/TabletPressureSection.qml
)
target_link_libraries(
    qindaqt_settings_input_qml
    PRIVATE QindaQt::TokensQml
            Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick
            Qt6::QuickControls2
)
set_target_properties(
    qindaqt_settings_input_qml PROPERTIES
    CXX_EXTENSIONS OFF
    INSTALL_RPATH "$ORIGIN/../../Tokens;$ORIGIN/../../Controls"
)
qindaqt_enable_warnings(qindaqt_settings_input_qml)

# AGENT-NOTE: The route ships inside the shared SettingsAppearanceRuntime
# component like every other Settings route; a separate component would
# leave the Input module out of the relocated product.
install(
    TARGETS qindaqt_settings_input_qml qindaqt_settings_input_qmlplugin
    RUNTIME DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Input"
        COMPONENT SettingsAppearanceRuntime
    LIBRARY DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Input"
        COMPONENT SettingsAppearanceRuntime
    ARCHIVE DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Input"
        COMPONENT SettingsAppearanceRuntime
)
install(
    FILES
        "${QINDAQT_INPUT_SETTINGS_QML_OUTPUT_DIRECTORY}/qmldir"
        "${QINDAQT_INPUT_SETTINGS_QML_OUTPUT_DIRECTORY}/qindaqt_settings_input.qmltypes"
        qml/InputKeyboardSection.qml
        qml/InputPage.qml
        qml/InputPointerSection.qml
        qml/InputShortcutRow.qml
        qml/InputShortcutsSection.qml
        qml/InputTabletSection.qml
        qml/InputTouchSection.qml
        qml/InputControllerSection.qml
        ${controller_mapper_qml}
        qml/ControllerBindingEditor.qml
        qml/InputCombinationEditor.qml
        qml/InputEditorDialog.qml
        qml/InputEditorFooter.qml
        qml/InputMacrosSection.qml
        qml/InputMacroEditor.qml
        qml/MacroStepEditor.qml
        qml/ControllerPagesSection.qml
        qml/ControllerPageEditor.qml
        qml/ShortcutCaptureButton.qml
        qml/TabletAreaCanvas.qml
        qml/TabletAreaEditor.qml
        qml/TabletAreaGeometry.js
        qml/TabletCalibrationOverlay.qml
        qml/TabletCalibrationSection.qml
        qml/TabletMapDiagram.qml
        qml/TabletMappingSection.qml
        qml/TabletPadSection.qml
        qml/TabletPressureScribble.qml
        qml/TabletPressureSection.qml
    DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Input"
    COMPONENT SettingsAppearanceRuntime
)
install(
    FILES qml/controller-art/CREDITS.md
    DESTINATION "${CMAKE_INSTALL_DATADIR}/qindaqt/controller-art"
    COMPONENT SettingsAppearanceRuntime
)

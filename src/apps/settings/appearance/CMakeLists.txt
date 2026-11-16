# SPDX-License-Identifier: GPL-3.0-or-later

# Appearance domain of the first-party settings application: validated
# appearance values, pure QST-1 preview projection, and the Settings1-backed
# route model. Consumes only public service client, themes, and design-token
# boundaries; the qindaqt-settings executable owns the route seam.
find_package(Qt6 6.11 REQUIRED COMPONENTS DBus)

qt_add_library(qindaqt_settings_appearance STATIC)
target_sources(
    qindaqt_settings_appearance
    PRIVATE
        include/qindaqt/apps/settings_appearance/theme_workbench.h
        theme_workbench.cpp
        include/qindaqt/apps/settings_appearance/theme_editing_composition.h
        theme_editing_composition.cpp
        appearance_values.cpp
        appearance_preview.cpp
        appearance_qml_composition.cpp
        appearance_settings_model.cpp
        appearance_settings_model_draft.cpp
        appearance_settings_model_preview.cpp
        appearance_settings_model_results.cpp
        appearance_theme_catalog.cpp
        window_decoration_controller.cpp
        wallpaper_catalog.cpp
        user_wallpaper_catalog.cpp
        appearance_settings_model_wallpaper.cpp
        wallpaper_target_catalog.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/apps/settings_appearance/appearance_values.h
            include/qindaqt/apps/settings_appearance/theme_workbench.h
            include/qindaqt/apps/settings_appearance/theme_editing_composition.h
            include/qindaqt/apps/settings_appearance/appearance_preview.h
            include/qindaqt/apps/settings_appearance/appearance_qml_composition.h
            include/qindaqt/apps/settings_appearance/appearance_settings_model.h
            include/qindaqt/apps/settings_appearance/appearance_theme_catalog.h
            include/qindaqt/apps/settings_appearance/window_decoration_controller.h
            include/qindaqt/apps/settings_appearance/wallpaper_catalog.h
            include/qindaqt/apps/settings_appearance/user_wallpaper_catalog.h
            include/qindaqt/apps/settings_appearance/wallpaper_target_catalog.h
)
target_link_libraries(
    qindaqt_settings_appearance
    PRIVATE QindaQt::CompositorNames
    # TokenFacade's implementation lives in the shared QindaQt.Tokens QML
    # module library; the static DesignTokens value library does not carry it.
    # qindaqt_native_palette projects the same tokens into the QPalette that
    # ordinary Qt applications receive, so the Themes section can reflect the
    # combined QST + Qt6 platform-theme truth (ADR-0115).
    # ADR-0286: the shared wallpaper-choice codec, and the public read-only
    # Display1 client whose outputs name the displays a wallpaper can target.
    PUBLIC QindaQt::SettingsClient QindaQt::DesignTokens QindaQt::TokensQml QindaQt::AppAppearance
           QindaQt::DecorationPainter QindaQt::WallpaperAssignments QindaQt::DisplayClient
           qindaqt_themes qindaqt_native_palette Qt6::Core Qt6::DBus Qt6::Gui Qt6::Qml
)
target_include_directories(
    qindaqt_settings_appearance
    PUBLIC ${PROJECT_SOURCE_DIR}/src/platform/qt_theme
)
target_compile_features(qindaqt_settings_appearance PUBLIC cxx_std_20)
set_target_properties(
    qindaqt_settings_appearance
    PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
)
qindaqt_enable_warnings(qindaqt_settings_appearance)

set(QINDAQT_APPEARANCE_QML_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/qml/QindaQt/SettingsApp/Appearance")
qt_add_library(qindaqt_settings_appearance_qml SHARED)
qt_add_qml_module(
    qindaqt_settings_appearance_qml
    URI QindaQt.SettingsApp.Appearance
    VERSION 1.0
    CLASS_NAME QindaQtSettingsAppearancePlugin
    OUTPUT_DIRECTORY "${QINDAQT_APPEARANCE_QML_OUTPUT_DIRECTORY}"
    TYPEINFO qindaqt_settings_appearance.qmltypes
    SOURCES
        include/qindaqt/apps/settings_appearance/appearance_window_preview.h
        appearance_window_preview.cpp
        appearance_preview_window.cpp
        include/qindaqt/apps/settings_appearance/appearance_container_preview.h
        appearance_container_preview.cpp
    QML_FILES
        qml/ChromeChoice.qml
        qml/ChromeMenuChoice.qml
        qml/DecorationChoiceCard.qml
        qml/DecorationDocumentCard.qml
        qml/DecorationDocumentChooser.qml
        qml/ThemeThumbnailCard.qml
        qml/WindowDecorationChooser.qml
        qml/AppearanceFontSection.qml
        qml/AppearanceTextSizeSection.qml
        qml/AppearancePage.qml
        qml/AppearanceThemeSection.qml
        qml/ThemeWorkbenchSection.qml
        qml/AppearanceWallpaperSection.qml
        qml/AppearanceWindowsSection.qml
        qml/SegmentedChoiceRow.qml
        qml/TitleBarOptions.qml
        qml/WallpaperAssignmentList.qml
        qml/WallpaperGallery.qml
        qml/WallpaperScopePicker.qml
)
target_link_libraries(
    qindaqt_settings_appearance_qml
    # AGENT-CONTRACT: the preview window paints through the shared decoration
    # painter and the real Fusion QStyle (ADR-0127); it links no settings
    # model, so this shared module carries no second copy of route code.
    PRIVATE QindaQt::TokensQml QindaQt::DecorationPainter QindaQt::HybridChrome Qt6::Core Qt6::Gui
            Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Widgets
)
# The generated QML type-registration unit includes the QML_ELEMENT header by
# its file name (desktop-surface precedent); expose its directory privately.
target_include_directories(
    qindaqt_settings_appearance_qml
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/qindaqt/apps/settings_appearance"
)
set_target_properties(
    qindaqt_settings_appearance_qml
    PROPERTIES
        CXX_EXTENSIONS OFF
        # AGENT-CONTRACT: Sibling QML modules (Tokens, Controls) resolve from
        # the installed QML tree; keep the relative rpath so a staged or
        # relocated prefix stays runnable.
        INSTALL_RPATH "$ORIGIN/../../Tokens;$ORIGIN/../../Controls"
)
qindaqt_enable_warnings(qindaqt_settings_appearance_qml)

# AGENT-NOTE: The backing library and generated plugin must remain beside
# qmldir in an installed prefix; see the Tokens module for the same contract.
install(
    TARGETS qindaqt_settings_appearance_qml qindaqt_settings_appearance_qmlplugin
    RUNTIME DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Appearance"
        COMPONENT SettingsAppearanceRuntime
    LIBRARY DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Appearance"
        COMPONENT SettingsAppearanceRuntime
    ARCHIVE DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Appearance"
        COMPONENT SettingsAppearanceRuntime
)
install(
    FILES
        "${QINDAQT_APPEARANCE_QML_OUTPUT_DIRECTORY}/qmldir"
        "${QINDAQT_APPEARANCE_QML_OUTPUT_DIRECTORY}/qindaqt_settings_appearance.qmltypes"
    DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Appearance"
    COMPONENT SettingsAppearanceRuntime
)
install(
    FILES
        qml/DecorationChoiceCard.qml
        qml/DecorationDocumentCard.qml
        qml/DecorationDocumentChooser.qml
        qml/ThemeThumbnailCard.qml
        qml/WindowDecorationChooser.qml
        qml/AppearanceFontSection.qml
        qml/AppearanceTextSizeSection.qml
        qml/AppearancePage.qml
        qml/AppearanceThemeSection.qml
        qml/ThemeWorkbenchSection.qml
        qml/AppearanceWallpaperSection.qml
        qml/AppearanceWindowsSection.qml
        qml/SegmentedChoiceRow.qml
        qml/WallpaperAssignmentList.qml
        qml/WallpaperGallery.qml
        qml/WallpaperScopePicker.qml
    DESTINATION "${QT6_INSTALL_QML}/QindaQt/SettingsApp/Appearance"
    COMPONENT SettingsAppearanceRuntime
)

# Public artwork layout shared by Appearance Settings and installed sessions.
install(
    DIRECTORY "${PROJECT_SOURCE_DIR}/data/wallpapers/"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/qindaqt/wallpapers"
    COMPONENT SettingsAppearanceRuntime
)
install(
    DIRECTORY "${PROJECT_SOURCE_DIR}/data/icons/QindaQt"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons"
    COMPONENT SettingsAppearanceRuntime
)

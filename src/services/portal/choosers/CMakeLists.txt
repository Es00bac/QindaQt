# SPDX-License-Identifier: GPL-3.0-or-later
# UI stays outside the resident; only public Qt widgets/model and native parent.
set(chooser_sources main.cpp chooser_dialog.cpp chooser_dialog.h choice_controls.cpp choice_controls.h
    file_filter_proxy.cpp file_filter_proxy.h file_chooser_dialog.cpp file_chooser_dialog.h
    media_presenter.cpp media_presenter.h media_sidebar.cpp media_sidebar.h
    media_composition.cpp media_composition.h app_chooser_dialog.cpp app_chooser_dialog.h)
# Navigation, places, location and preview components of the file chooser.
# Separate from the dialog so each has a unit test; File Manager bookmarks
# arrive only through its public read-only reader (ADR-0450).
qt_add_library(qindaqt_portal_chooser_places STATIC
    chooser_history.cpp chooser_history.h chooser_places.cpp chooser_places.h
    chooser_places_sidebar.cpp chooser_places_sidebar.h chooser_location.cpp chooser_location.h
    chooser_nav_bar.cpp chooser_nav_bar.h chooser_preview.cpp chooser_preview.h
    chooser_preview_pane.cpp chooser_preview_pane.h)
target_include_directories(qindaqt_portal_chooser_places PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qindaqt_portal_chooser_places PUBLIC Qt6::Widgets QindaQt::FileManagerBookmarksReader)
target_compile_features(qindaqt_portal_chooser_places PUBLIC cxx_std_20)
set_target_properties(qindaqt_portal_chooser_places PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_portal_chooser_places)
add_library(QindaQt::PortalChooserPlaces ALIAS qindaqt_portal_chooser_places)
qt_add_executable(qindaqt-portal-chooser ${chooser_sources})
target_link_libraries(qindaqt-portal-chooser PRIVATE QindaQt::PortalChooserPolicy QindaQt::ForeignParent QindaQt::RemovableMediaClient QindaQt::RemovableMediaLaunch QindaQt::PortalChooserPlaces Qt6::Widgets)
qindaqt_enable_warnings(qindaqt-portal-chooser)
install(TARGETS qindaqt-portal-chooser RUNTIME DESTINATION "${KDE_INSTALL_LIBEXECDIR}" COMPONENT QindaQtPortalP0)

# SPDX-License-Identifier: LGPL-3.0-or-later
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Quick Qml Quick3D)
qt_add_library(qindaqt_screensaver_runtime STATIC)
add_library(QindaQt::ScreensaverRuntime ALIAS qindaqt_screensaver_runtime)
target_sources(qindaqt_screensaver_runtime PRIVATE
    src/saver_configuration.cpp src/frame_clock.cpp src/frame_cadence.cpp src/frame_cadence_p.h src/battery_projection.cpp src/battery_projection_p.h src/saver_dismissal.cpp src/saver_dismissal_p.h src/display_telemetry.cpp src/saver_environment.cpp
    PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/qindaqt/screensaver_runtime/saver_configuration.h
    include/qindaqt/screensaver_runtime/frame_clock.h
    include/qindaqt/screensaver_runtime/display_telemetry.h
    include/qindaqt/screensaver_runtime/saver_environment.h)
target_link_libraries(qindaqt_screensaver_runtime PUBLIC QindaQt::DesktopControls QindaQt::ScreensaverAnimation
    QindaQt::SettingsClient QindaQt::DisplayClient QindaQt::SystemTelemetry Qt6::Core Qt6::Gui Qt6::Quick Qt6::Qml)
target_link_libraries(qindaqt_screensaver_runtime PRIVATE QindaQt::PowerClient QindaQt::PowerProtocol)
qt_add_resources(qindaqt_screensaver_runtime saver_surface PREFIX "/qindaqt/savers"
    BASE qml FILES qml/SaverSurface.qml qml/TelemetryPanel.qml qml/RunnerSurface.qml)
target_compile_features(qindaqt_screensaver_runtime PUBLIC cxx_std_20)
qindaqt_enable_warnings(qindaqt_screensaver_runtime)
install(TARGETS qindaqt_screensaver_runtime EXPORT QindaQtTargets FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
qt_add_executable(qindaqt-screensaver runner/main.cpp)
target_include_directories(qindaqt-screensaver PRIVATE src)
target_link_libraries(qindaqt-screensaver PRIVATE QindaQt::ScreensaverRuntime)
qindaqt_enable_warnings(qindaqt-screensaver)
install(TARGETS qindaqt-screensaver RUNTIME DESTINATION "${KDE_INSTALL_BINDIR}" COMPONENT Shell)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/data/screensavers/tidal-observatory"
    DESTINATION "${KDE_INSTALL_DATADIR}/qindaqt/screensavers" COMPONENT Shell)
# The Lantern: three finished night paintings held still (ADR-0455).
install(DIRECTORY "${PROJECT_SOURCE_DIR}/data/screensavers/the-lantern"
    DESTINATION "${KDE_INSTALL_DATADIR}/qindaqt/screensavers" COMPONENT Shell)
# Kintsugi Nocturne: Urushi lacquer & washi scene (ADR-0465).
install(DIRECTORY "${PROJECT_SOURCE_DIR}/data/screensavers/urushi-kintsugi"
    DESTINATION "${KDE_INSTALL_DATADIR}/qindaqt/screensavers" COMPONENT Shell)

install(DIRECTORY "${PROJECT_SOURCE_DIR}/data/screensavers/kinetica-orbit"
    DESTINATION "${KDE_INSTALL_DATADIR}/qindaqt/screensavers" COMPONENT Shell)
# AGENT-GUARD: the painted production study is not the requested finished
# anime sequence. Ordinary packages must not advertise it as delivery.
option(QINDAQT_INSTALL_NEON_STUDY "Install unfinished Neon Confluence production study for developer QA" OFF)
if(QINDAQT_INSTALL_NEON_STUDY)
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/data/screensavers/neon-confluence"
        DESTINATION "${KDE_INSTALL_DATADIR}/qindaqt/screensavers" COMPONENT Shell)
endif()
if(BUILD_TESTING)
    qt_add_executable(qindaqt-private-screensaver runner/main.cpp)
    target_compile_definitions(qindaqt-private-screensaver PRIVATE QINDAQT_PRIVATE_SAVER_FIXTURE)
    target_include_directories(qindaqt-private-screensaver PRIVATE src)
    target_link_libraries(qindaqt-private-screensaver PRIVATE QindaQt::ScreensaverRuntime)
    qindaqt_enable_warnings(qindaqt-private-screensaver)
endif()

# SPDX-License-Identifier: LGPL-3.0-or-later
find_package(Qt6 6.11 REQUIRED COMPONENTS ShaderTools)
qt_add_library(qindaqt_screensaver_animation STATIC)
add_library(QindaQt::ScreensaverAnimation ALIAS qindaqt_screensaver_animation)
target_sources(qindaqt_screensaver_animation PRIVATE src/score.cpp src/scene_residency.cpp
    PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/qindaqt/screensaver_animation/score.h
    include/qindaqt/screensaver_animation/scene_residency.h)
target_link_libraries(qindaqt_screensaver_animation PUBLIC Qt6::Core Qt6::Qml Qt6::Quick)
qt_add_resources(qindaqt_screensaver_animation animation_surfaces PREFIX "/qindaqt/animation"
    BASE qml FILES qml/PaintedBust.qml qml/PaintedLevel.qml qml/ProjectedSurface.qml qml/LivingPlate.qml)
qt_add_shaders(qindaqt_screensaver_animation animation_shaders
    PREFIX "/qindaqt/animation/shaders" BASE shaders BATCHABLE
    FILES shaders/painted_bust.vert shaders/painted_bust.frag shaders/painted_joint.vert
    shaders/painted_joint.frag shaders/living_plate.frag)
target_compile_features(qindaqt_screensaver_animation PUBLIC cxx_std_20)
qindaqt_enable_warnings(qindaqt_screensaver_animation)
install(TARGETS qindaqt_screensaver_animation EXPORT QindaQtTargets FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
if(BUILD_TESTING)
    qt_add_executable(qindaqt-saver-studio studio/main.cpp studio/studio_document.cpp studio/studio_document.h
        studio/frame_strip_capture.cpp studio/frame_strip_capture.h studio/production_document.cpp studio/production_document.h)
    qt_add_resources(qindaqt-saver-studio studio_view PREFIX "/qindaqt/studio"
        BASE studio FILES studio/Studio.qml studio/ProductionPanel.qml)
    target_compile_definitions(qindaqt-saver-studio PRIVATE QINDAQT_NEON_BUILD_TOOL="${PROJECT_SOURCE_DIR}/tools/build-neon-scene-index.py")
    target_link_libraries(qindaqt-saver-studio PRIVATE QindaQt::ScreensaverRuntime Qt6::QuickControls2)
    qindaqt_enable_warnings(qindaqt-saver-studio)
endif()

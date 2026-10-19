# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_animation_score_tests tst_score.cpp)
target_link_libraries(qindaqt_animation_score_tests PRIVATE QindaQt::ScreensaverAnimation Qt6::Test)
qindaqt_enable_warnings(qindaqt_animation_score_tests)
add_test(NAME qindaqt.animation-score COMMAND qindaqt_animation_score_tests)
set_tests_properties(qindaqt.animation-score PROPERTIES LABELS "screensaver;animation" TIMEOUT 30)
qt_add_executable(qindaqt_scene_residency_tests tst_scene_residency.cpp)
target_link_libraries(qindaqt_scene_residency_tests PRIVATE QindaQt::ScreensaverAnimation Qt6::Test)
qindaqt_enable_warnings(qindaqt_scene_residency_tests)
add_test(NAME qindaqt.animation-residency COMMAND qindaqt_scene_residency_tests)
set_tests_properties(qindaqt.animation-residency PROPERTIES LABELS "screensaver;animation" TIMEOUT 10)
qt_add_executable(qindaqt_animation_scene_tests tst_motion_scene.cpp)
target_link_libraries(qindaqt_animation_scene_tests PRIVATE QindaQt::ScreensaverAnimation Qt6::Quick Qt6::Test)
target_compile_definitions(qindaqt_animation_scene_tests PRIVATE
    CONFLUENCE_SOURCE="${PROJECT_SOURCE_DIR}/data/screensavers/neon-confluence")
qindaqt_enable_warnings(qindaqt_animation_scene_tests)
add_test(NAME qindaqt.animation-motion-scene COMMAND qindaqt_animation_scene_tests)
set_tests_properties(qindaqt.animation-motion-scene PROPERTIES LABELS "screensaver;animation;qml"
    TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
qt_add_executable(qindaqt_cutout_figure_tests tst_cutout_figure.cpp)
target_link_libraries(qindaqt_cutout_figure_tests PRIVATE QindaQt::ScreensaverAnimation Qt6::Quick Qt6::Test)
target_compile_definitions(qindaqt_cutout_figure_tests PRIVATE
    CONFLUENCE_SOURCE="${PROJECT_SOURCE_DIR}/data/screensavers/neon-confluence")
qindaqt_enable_warnings(qindaqt_cutout_figure_tests)
add_test(NAME qindaqt.animation-cutout-figure COMMAND qindaqt_cutout_figure_tests)
set_tests_properties(qindaqt.animation-cutout-figure PROPERTIES LABELS "screensaver;animation;qml"
    TIMEOUT 10 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME qindaqt.animation-cutout-metadata COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_cutout_metadata.py")
set_tests_properties(qindaqt.animation-cutout-metadata PROPERTIES LABELS "screensaver;animation;authoring" TIMEOUT 10)
add_test(NAME qindaqt.animation-vector-metadata COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_vector_cast.py")
set_tests_properties(qindaqt.animation-vector-metadata PROPERTIES LABELS "screensaver;animation;authoring" TIMEOUT 10)
add_test(NAME qindaqt.animation-people-metadata COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_people_metadata.py")
set_tests_properties(qindaqt.animation-people-metadata PROPERTIES LABELS "screensaver;animation;authoring" TIMEOUT 10)
add_test(NAME qindaqt.animation-mannequin-reference COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/neon-motion-reference.py" --check)
set_tests_properties(qindaqt.animation-mannequin-reference PROPERTIES LABELS "screensaver;animation;authoring;qml" TIMEOUT 30)
add_test(NAME qindaqt.animation-studio-failure COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/studio_failure_case.py" "$<TARGET_FILE:qindaqt-saver-studio>")
set_tests_properties(qindaqt.animation-studio-failure PROPERTIES LABELS "screensaver;animation;studio" TIMEOUT 30)
qt_add_executable(qindaqt_studio_capture_tests tst_studio_capture.cpp
    "${PROJECT_SOURCE_DIR}/src/screensaver_animation/studio/studio_document.cpp"
    "${PROJECT_SOURCE_DIR}/src/screensaver_animation/studio/frame_strip_capture.cpp")
target_include_directories(qindaqt_studio_capture_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/screensaver_animation/studio")
target_link_libraries(qindaqt_studio_capture_tests PRIVATE QindaQt::ScreensaverRuntime Qt6::Test)
qindaqt_enable_warnings(qindaqt_studio_capture_tests)
add_test(NAME qindaqt.animation-studio-cut-readiness COMMAND qindaqt_studio_capture_tests)
set_tests_properties(qindaqt.animation-studio-cut-readiness PROPERTIES LABELS "screensaver;animation;studio;qml"
    TIMEOUT 10 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
qt_add_executable(qindaqt_production_document_tests tst_production_document.cpp
    "${PROJECT_SOURCE_DIR}/src/screensaver_animation/studio/production_document.cpp")
target_include_directories(qindaqt_production_document_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/screensaver_animation/studio")
target_compile_definitions(qindaqt_production_document_tests PRIVATE PRODUCTION_SCRIPT="${PROJECT_SOURCE_DIR}/tools/build-neon-scene-index.py")
target_link_libraries(qindaqt_production_document_tests PRIVATE Qt6::Gui Qt6::Test)
qindaqt_enable_warnings(qindaqt_production_document_tests)
add_test(NAME qindaqt.animation-production-document COMMAND qindaqt_production_document_tests)
set_tests_properties(qindaqt.animation-production-document PROPERTIES LABELS "screensaver;animation;studio"
    TIMEOUT 10 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

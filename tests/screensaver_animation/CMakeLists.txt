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
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME qindaqt.animation-studio-failure COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/studio_failure_case.py" "$<TARGET_FILE:qindaqt-saver-studio>")
set_tests_properties(qindaqt.animation-studio-failure PROPERTIES LABELS "screensaver;animation;studio" TIMEOUT 30)

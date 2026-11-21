# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_saver_cadence_tests tst_frame_cadence.cpp)
target_include_directories(qindaqt_saver_cadence_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/screensaver_runtime/src")
target_link_libraries(qindaqt_saver_cadence_tests PRIVATE QindaQt::ScreensaverRuntime QindaQt::PowerProtocol Qt6::Test)
qindaqt_enable_warnings(qindaqt_saver_cadence_tests)
add_test(NAME qindaqt.saver-frame-cadence COMMAND qindaqt_saver_cadence_tests)
set_tests_properties(qindaqt.saver-frame-cadence PROPERTIES LABELS "screensaver;power" TIMEOUT 10)
qt_add_executable(qindaqt_saver_runtime_tests tst_saver_runtime.cpp ../support/settings_client_fixture.h)
target_link_libraries(qindaqt_saver_runtime_tests PRIVATE QindaQt::ScreensaverRuntime Qt6::Test)
qindaqt_enable_warnings(qindaqt_saver_runtime_tests)
add_test(NAME qindaqt.saver-runtime COMMAND qindaqt_saver_runtime_tests)
set_tests_properties(qindaqt.saver-runtime PROPERTIES LABELS "screensaver;settings;display" TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
qt_add_executable(qindaqt_saver_presentation_tests tst_frame_presentation.cpp)
target_link_libraries(qindaqt_saver_presentation_tests PRIVATE QindaQt::ScreensaverRuntime Qt6::Test)
qindaqt_enable_warnings(qindaqt_saver_presentation_tests)
add_test(NAME qindaqt.saver-frame-presentation COMMAND qindaqt_saver_presentation_tests)
set_tests_properties(qindaqt.saver-frame-presentation PROPERTIES LABELS "screensaver;display;qml"
    TIMEOUT 10 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
# Input that ends a running saver: grace from the first presented frame and
# pointer hysteresis (the "Preview does nothing" defect of 2026-11-16).
qt_add_executable(qindaqt_saver_dismissal_tests tst_saver_dismissal.cpp)
target_include_directories(qindaqt_saver_dismissal_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/screensaver_runtime/src")
target_link_libraries(qindaqt_saver_dismissal_tests PRIVATE QindaQt::ScreensaverRuntime Qt6::Test)
qindaqt_enable_warnings(qindaqt_saver_dismissal_tests)
add_test(NAME qindaqt.saver-dismissal COMMAND qindaqt_saver_dismissal_tests)
set_tests_properties(qindaqt.saver-dismissal PROPERTIES LABELS "screensaver" TIMEOUT 10)

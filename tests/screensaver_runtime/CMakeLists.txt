# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_executable(qindaqt_saver_runtime_tests tst_saver_runtime.cpp ../support/settings_client_fixture.h)
target_link_libraries(qindaqt_saver_runtime_tests PRIVATE QindaQt::ScreensaverRuntime Qt6::Test)
qindaqt_enable_warnings(qindaqt_saver_runtime_tests)
add_test(NAME qindaqt.saver-runtime COMMAND qindaqt_saver_runtime_tests)
set_tests_properties(qindaqt.saver-runtime PROPERTIES LABELS "screensaver;settings;display" TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

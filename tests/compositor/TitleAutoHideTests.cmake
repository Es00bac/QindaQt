# SPDX-License-Identifier: GPL-3.0-or-later
#
# Auto-hidden maximized title bars (ADR-0463). Its own file for the same
# reason as ContainerMaximizeTests.cmake: tests/compositor/CMakeLists.txt is
# past its shape budget. Three behaviours, three executables.

# When the bar is shown: dwell, linger, press. Pure, no KWin.
qt_add_executable(
    qindaqt_title_reveal_policy_tests
    tst_titlerevealpolicy.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/titlerevealpolicy.cpp"
)
target_include_directories(
    qindaqt_title_reveal_policy_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(
    qindaqt_title_reveal_policy_tests
    PRIVATE Qt6::Core Qt6::Test
)
target_compile_features(qindaqt_title_reveal_policy_tests PRIVATE cxx_std_20)
qindaqt_enable_warnings(qindaqt_title_reveal_policy_tests)
add_test(
    NAME compositor.title-reveal-policy
    COMMAND qindaqt_title_reveal_policy_tests
)

# Where a hidden container row sits: placement above the maximize area.
qt_add_executable(
    qindaqt_hybrid_container_title_autohide_tests
    tst_hybridcontainertitleautohide.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerplacement.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainermaximize.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainershade.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerrescue.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridoutputrescue.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridshadestripgeometry.cpp"
)
target_include_directories(
    qindaqt_hybrid_container_title_autohide_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(
    qindaqt_hybrid_container_title_autohide_tests
    PRIVATE
        QindaQt::Hybrid
        QindaQt::WindowManagement
        QindaQt::HybridChrome
        QindaQt::HybridConstraints
        QindaQt::HybridInput
        Qt6::Test
)
add_test(
    NAME compositor.hybrid-container-title-autohide
    COMMAND qindaqt_hybrid_container_title_autohide_tests
)

# Where a hidden container row is addressed: chrome manager hit routing.
qt_add_executable(
    qindaqt_chrome_title_reveal_tests
    tst_kwinchrometitlereveal.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridstackingorder.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinchromehitrouting.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinchromemanager.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplanlocalizer.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplancomparison.cpp"
)
target_include_directories(
    qindaqt_chrome_title_reveal_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(
    qindaqt_chrome_title_reveal_tests
    PRIVATE
        QindaQtKWin::kwin
        QindaQt::Hybrid
        QindaQt::WindowManagement
        QindaQt::HybridChrome
        QindaQt::HybridInput
        qindaqt_hybrid_chrome_pointer_router
        Qt6::Widgets
        Qt6::Test
)
add_test(
    NAME compositor.chrome-title-reveal
    COMMAND qindaqt_chrome_title_reveal_tests
)
set_tests_properties(
    compositor.chrome-title-reveal
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

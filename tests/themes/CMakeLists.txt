# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(qindaqt_theme_tests tst_themes.cpp)
target_link_libraries(qindaqt_theme_tests PRIVATE qindaqt_themes Qt6::Test)
target_compile_definitions(qindaqt_theme_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_theme_tests)
add_test(NAME qindaqt.theme-formats COMMAND qindaqt_theme_tests)

qt_add_executable(qindaqt_decoration_theme_tests tst_decoration_themes.cpp)
target_link_libraries(qindaqt_decoration_theme_tests PRIVATE qindaqt_themes Qt6::Test)
target_compile_definitions(
    qindaqt_decoration_theme_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
qindaqt_enable_warnings(qindaqt_decoration_theme_tests)
add_test(NAME qindaqt.decoration-theme-formats COMMAND qindaqt_decoration_theme_tests)

qt_add_executable(qindaqt_icon_theme_catalog_tests tst_icon_theme_catalog.cpp)
target_link_libraries(qindaqt_icon_theme_catalog_tests PRIVATE qindaqt_themes Qt6::Test)
qindaqt_enable_warnings(qindaqt_icon_theme_catalog_tests)
add_test(NAME qindaqt.icon-theme-catalog COMMAND qindaqt_icon_theme_catalog_tests)

# ADR-0393: the shell merges every XDG theme directory (low to high precedence).
qt_add_executable(qindaqt_theme_catalog_merge_tests tst_theme_catalog_merge.cpp)
target_link_libraries(qindaqt_theme_catalog_merge_tests PRIVATE qindaqt_themes Qt6::Test)
target_compile_definitions(
    qindaqt_theme_catalog_merge_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
qindaqt_enable_warnings(qindaqt_theme_catalog_merge_tests)
add_test(NAME qindaqt.theme-catalog-merge COMMAND qindaqt_theme_catalog_merge_tests)

qt_add_executable(qindaqt_live_theme_catalog_tests tst_live_theme_catalog.cpp)
target_link_libraries(qindaqt_live_theme_catalog_tests PRIVATE qindaqt_themes Qt6::Test)
target_compile_definitions(qindaqt_live_theme_catalog_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
qindaqt_enable_warnings(qindaqt_live_theme_catalog_tests)
add_test(NAME qindaqt.live-theme-catalog COMMAND qindaqt_live_theme_catalog_tests)

# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(qindaqt_decoration_painter_tests tst_decoration_painter.cpp)
target_link_libraries(
    qindaqt_decoration_painter_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
target_compile_definitions(
    qindaqt_decoration_painter_tests
    PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
qindaqt_enable_warnings(qindaqt_decoration_painter_tests)
add_test(NAME qindaqt.decoration-painter COMMAND qindaqt_decoration_painter_tests)
set_tests_properties(
    qindaqt.decoration-painter
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(qindaqt_member_handle_layout_tests tst_member_handle_layout.cpp)
target_link_libraries(
    qindaqt_member_handle_layout_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_member_handle_layout_tests)
add_test(NAME qindaqt.member-handle-layout COMMAND qindaqt_member_handle_layout_tests)
set_tests_properties(
    qindaqt.member-handle-layout
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(qindaqt_decoration_documents_tests tst_decoration_documents.cpp)
target_link_libraries(
    qindaqt_decoration_documents_tests
    PRIVATE QindaQt::DecorationPainter qindaqt_themes Qt6::Gui Qt6::Test
)
target_compile_definitions(
    qindaqt_decoration_documents_tests
    PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
qindaqt_enable_warnings(qindaqt_decoration_documents_tests)
add_test(NAME qindaqt.decoration-documents COMMAND qindaqt_decoration_documents_tests)
set_tests_properties(
    qindaqt.decoration-documents
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# Named window-button styles and title-bar options (ADR-0264).
qt_add_executable(qindaqt_decoration_button_styles_tests
    tst_decoration_button_styles.cpp legacy_button_painters.h)
target_link_libraries(
    qindaqt_decoration_button_styles_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_decoration_button_styles_tests)
add_test(NAME qindaqt.decoration-button-styles COMMAND qindaqt_decoration_button_styles_tests)
set_tests_properties(
    qindaqt.decoration-button-styles
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(qindaqt_decoration_title_options_tests tst_decoration_title_options.cpp)
target_link_libraries(
    qindaqt_decoration_title_options_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_decoration_title_options_tests)
add_test(NAME qindaqt.decoration-title-options COMMAND qindaqt_decoration_title_options_tests)
set_tests_properties(
    qindaqt.decoration-title-options
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# The two maximized title-bar options (ADR-0463).
qt_add_executable(qindaqt_maximized_title_options_tests tst_maximized_title_options.cpp)
target_link_libraries(
    qindaqt_maximized_title_options_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_maximized_title_options_tests)
add_test(NAME qindaqt.maximized-title-options COMMAND qindaqt_maximized_title_options_tests)

qt_add_executable(qindaqt_decoration_shapes_tests tst_decoration_shapes.cpp)
target_compile_definitions(qindaqt_decoration_shapes_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(qindaqt_decoration_shapes_tests PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test)
qindaqt_enable_warnings(qindaqt_decoration_shapes_tests)
add_test(NAME qindaqt.decoration-shapes COMMAND qindaqt_decoration_shapes_tests)
set_tests_properties(qindaqt.decoration-shapes PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Qind Qompany "workshop issue" window chrome: chamfer tab, livery, keycaps.
qt_add_executable(qindaqt_decoration_chamfer_tests
    tst_decoration_chamfer.cpp chamfer_test_support.h)
target_compile_definitions(qindaqt_decoration_chamfer_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(
    qindaqt_decoration_chamfer_tests
    PRIVATE QindaQt::DecorationPainter qindaqt_themes Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_decoration_chamfer_tests)
add_test(NAME qindaqt.decoration-chamfer COMMAND qindaqt_decoration_chamfer_tests)
set_tests_properties(qindaqt.decoration-chamfer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Review PNGs for the workshop-issue chrome (written only when
# QINDAQT_REVIEW_DIR is set).
qt_add_executable(qindaqt_chamfer_review_tests tst_chamfer_review.cpp chamfer_test_support.h)
target_compile_definitions(qindaqt_chamfer_review_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(
    qindaqt_chamfer_review_tests
    PRIVATE QindaQt::DecorationPainter QindaQt::HybridChrome qindaqt_themes Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_chamfer_review_tests)
add_test(NAME qindaqt.decoration-chamfer-review COMMAND qindaqt_chamfer_review_tests)
set_tests_properties(
    qindaqt.decoration-chamfer-review
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# Chrome typography and the handlebar button style (ADR-0457).
qt_add_executable(qindaqt_chrome_typography_tests tst_chrome_typography.cpp)
target_link_libraries(
    qindaqt_chrome_typography_tests
    PRIVATE QindaQt::DecorationPainter Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_chrome_typography_tests)
add_test(NAME qindaqt.chrome-typography COMMAND qindaqt_chrome_typography_tests)
set_tests_properties(
    qindaqt.chrome-typography
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# Urushi lacquer-inlay chrome, medallions buttons, and active split member handles (ADR-0465).
qt_add_executable(qindaqt_decoration_inlay_tests tst_decoration_inlay.cpp chamfer_test_support.h)
target_compile_definitions(qindaqt_decoration_inlay_tests PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(
    qindaqt_decoration_inlay_tests
    PRIVATE QindaQt::DecorationPainter QindaQt::HybridChrome qindaqt_themes Qt6::Gui Qt6::Test
)
qindaqt_enable_warnings(qindaqt_decoration_inlay_tests)
add_test(NAME qindaqt.decoration-inlay COMMAND qindaqt_decoration_inlay_tests)
set_tests_properties(
    qindaqt.decoration-inlay
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

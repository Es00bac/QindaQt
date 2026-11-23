# SPDX-License-Identifier: GPL-3.0-or-later

# The one renderer for QindaQt window chrome (ADR-0127). Linked into the
# KDecoration plugin (live windows) and the Settings Appearance preview; it
# depends on Qt Gui, the theme spec, and the presentation-neutral chrome
# palette types only, never on KDecoration or KWin.
find_package(Qt6 6.11 REQUIRED COMPONENTS Gui)

qt_add_library(qindaqt_decoration_painter STATIC)
add_library(QindaQt::DecorationPainter ALIAS qindaqt_decoration_painter)
target_sources(
    qindaqt_decoration_painter
    PRIVATE
        src/decoration_painter.cpp
        src/decoration_chamfer.cpp
        src/decoration_inlay.cpp
        src/decoration_press.cpp
        src/decoration_shadow.cpp
        src/decoration_chrome_map.cpp
        src/decoration_buttons.cpp
        src/decoration_button_painter.cpp
        src/decoration_keycap_painter.cpp
        src/decoration_medallion_painter.cpp
        src/decoration_stamp_painter.cpp
        src/decoration_button_styles.cpp
        src/chrome_preferences.cpp
        src/container_chrome_style.cpp
        src/member_handle.cpp
        src/worn_luna_title.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/decoration_painter/decoration_painter.h
            include/qindaqt/decoration_painter/chrome_preferences.h
            include/qindaqt/decoration_painter/decoration_shadow.h
            include/qindaqt/decoration_painter/decoration_button_style.h
)
target_link_libraries(
    qindaqt_decoration_painter
    PUBLIC
        QindaQt::HybridChrome
        qindaqt_themes
        Qt6::Gui
)
target_compile_features(qindaqt_decoration_painter PUBLIC cxx_std_20)
set_target_properties(
    qindaqt_decoration_painter
    PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
)
qindaqt_enable_warnings(qindaqt_decoration_painter)

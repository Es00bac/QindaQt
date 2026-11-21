# SPDX-License-Identifier: GPL-3.0-or-later

# This directory can configure independently while the parent integration remains
# a two-line add_subdirectory change in src/ and tests/.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.25)
    project(QindaQtCompositorBridgeTests LANGUAGES CXX)
    include(CTest)
    # Gui as well as Core and Test: the ADR-0230 PE icon reader decodes an
    # embedded icon into a QImage, so qindaqt_peicon_tests links Qt6::Gui
    # even though it needs no display. Without it this standalone
    # configure fails at generate time with 'Target qindaqt_peicon_tests
    # links to Qt6::Gui but the target was not found', and
    # compositor.kwin-plugin-dependency-contract reports the whole
    # standalone bridge as broken.
    find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Test)
    qt_standard_project_setup(REQUIRES 6.11)
    set(QINDAQT_BUILD_KWIN_PLUGIN OFF CACHE BOOL
        "Build only the compositor bridge in standalone tests" FORCE)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/core" core)
    add_subdirectory(
        "${CMAKE_CURRENT_LIST_DIR}/../../src/shell_visibility_protocol"
        shell_visibility_protocol
    )
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/compositor" compositor)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

string(REPLACE ";" "\\;" _qindaqt_test_cmake_prefix_path "${CMAKE_PREFIX_PATH}")

qt_add_executable(qindaqt_compositor_codec_tests tst_controlcodec.cpp)
target_link_libraries(
    qindaqt_compositor_codec_tests
    PRIVATE
        QindaQt::CompositorBridge
        Qt6::Test
)
add_test(NAME compositor.control-codec COMMAND qindaqt_compositor_codec_tests)

qt_add_executable(qindaqt_compositor_bridge_tests tst_containercontrolbridge.cpp)
target_link_libraries(
    qindaqt_compositor_bridge_tests
    PRIVATE
        QindaQt::CompositorBridge
        Qt6::Test
)
add_test(NAME compositor.transaction-bridge COMMAND qindaqt_compositor_bridge_tests)

# ADR-0230: Wine/Proton window identity. Both are pure parsers over file
# inputs (a synthetic PE built byte by byte in the fixture, and synthetic
# Steam ACF/VDF), so they need no display and no Steam or Wine installed.
qt_add_executable(qindaqt_peicon_tests tst_peicon.cpp peicon_test_fixture.h)
target_link_libraries(
    qindaqt_peicon_tests
    PRIVATE
        QindaQt::CompositorShellActions
        Qt6::Gui
        Qt6::Test
)
add_test(NAME compositor.pe-icon COMMAND qindaqt_peicon_tests)
set_tests_properties(
    compositor.pe-icon
    PROPERTIES
        LABELS "unit;pure;compositor;hostile"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(qindaqt_steam_app_identity_tests tst_steamappidentity.cpp)
target_link_libraries(
    qindaqt_steam_app_identity_tests
    PRIVATE
        QindaQt::CompositorShellActions
        Qt6::Test
)
add_test(NAME compositor.steam-app-identity COMMAND qindaqt_steam_app_identity_tests)
set_tests_properties(
    compositor.steam-app-identity
    PROPERTIES LABELS "unit;pure;compositor"
)

if(TARGET QindaQt::HybridChrome)
    qt_add_executable(qindaqt_chrome_appearance_palette_tests
        tst_chromeappearancepalette.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeappearancepalette.cpp"
    )
    target_include_directories(qindaqt_chrome_appearance_palette_tests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin")
    target_compile_definitions(qindaqt_chrome_appearance_palette_tests PRIVATE
        QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(qindaqt_chrome_appearance_palette_tests PRIVATE
        # The palette source derives chrome through the shared painter
        # (ADR-0127); the test compiles that source directly, so it needs the
        # same dependency as the compositor plugin.
        QindaQt::HybridChrome QindaQt::DecorationPainter qindaqt_themes Qt6::Test)
    add_test(NAME compositor.chrome-appearance-palette
        COMMAND qindaqt_chrome_appearance_palette_tests)
    # These construct a QGuiApplication, so they must name a platform. Without
    # this they default to xcb and pass only where a display happens to exist,
    # failing on a headless runner for a reason unrelated to what they assert.
    set_tests_properties(
        compositor.chrome-appearance-palette
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    # AGENT-GUARD: inside the HybridChrome guard, like every other module that
    # links it. compositor.kwin-plugin-dependency-contract reconfigures THIS
    # directory as a standalone project with KWin and KDecoration3 disabled and
    # requires it to configure; a module outside the guard that links
    # QindaQt::HybridChrome or qindaqt_hybrid_chrome_pointer_router fails there
    # with "the target was not found", and the contract row reports it as the
    # whole standalone bridge failing to configure.
    # AGENT-GUARD: this one needs a SECOND target as well, and the two live
    # behind different switches. QindaQt::HybridChrome is unconditional in
    # src/hybrid_chrome, while qindaqt_hybrid_chrome_pointer_router is declared
    # inside src/compositor's QINDAQT_BUILD_KWIN_PLUGIN branch. Guarded on
    # HybridChrome alone, a -DQINDAQT_BUILD_KWIN_PLUGIN=OFF configure succeeds
    # and then fails at LINK time with "cannot find
    # -lqindaqt_hybrid_chrome_pointer_router" - after ~4800 of 5500 targets,
    # which is an expensive way to learn it. Ask for what it actually links.
    if(TARGET qindaqt_hybrid_chrome_pointer_router)
        include("${CMAKE_CURRENT_LIST_DIR}/ContainerChromeBadgeTests.cmake")
    endif()
endif()

# ADR-0232: the upper-left pointer corner. The reservation discipline and the
# announced (edge, action) strings, over a recording reserver, so this needs
# no KWin and no display. It links the display-free library the pure half
# lives in, not the plugin.
#
# AGENT-GUARD: that library, qindaqt_hybrid_chrome_pointer_router, is declared
# inside src/compositor's QINDAQT_BUILD_KWIN_PLUGIN branch. Ask for it by name
# rather than assuming it exists - registering this target unguarded is the
# same mistake that made a -DQINDAQT_BUILD_KWIN_PLUGIN=OFF configure succeed
# and then fail at link time after ~4800 of 5500 targets.
if(TARGET qindaqt_hybrid_chrome_pointer_router)
qt_add_executable(qindaqt_pointer_corner_tests tst_pointercorner.cpp)
target_include_directories(
    qindaqt_pointer_corner_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(
    qindaqt_pointer_corner_tests
    PRIVATE qindaqt_hybrid_chrome_pointer_router Qt6::Test
)
set_target_properties(
    qindaqt_pointer_corner_tests PROPERTIES AUTOMOC ON CXX_EXTENSIONS OFF
)
add_test(NAME compositor.pointer-corner COMMAND qindaqt_pointer_corner_tests)
set_tests_properties(
    compositor.pointer-corner
    PROPERTIES
        TIMEOUT 20
        LABELS "unit;pure;compositor"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
    # KWin's imported target is directory-scoped to src/compositor until this
    # sibling test directory imports it for the callback-signature test.
    find_package(Qt6 6.11 REQUIRED COMPONENTS Widgets)
    find_package(QindaQtKWin 6.6.6.1 EXACT REQUIRED CONFIG)
if(TARGET QindaQtKWin::kwin)
    qt_add_executable(
        qindaqt_kwin_pointer_corner_reserver_tests
        tst_kwinpointercornerreserver.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinpointercornerreserver.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinpointercornerreserver.h"
    )
    target_include_directories(
        qindaqt_kwin_pointer_corner_reserver_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_pointer_corner_reserver_tests
        PRIVATE qindaqt_hybrid_chrome_pointer_router QindaQtKWin::kwin Qt6::Test
    )
    set_target_properties(
        qindaqt_kwin_pointer_corner_reserver_tests
        PROPERTIES AUTOMOC ON CXX_EXTENSIONS OFF
    )
    qindaqt_enable_warnings(qindaqt_kwin_pointer_corner_reserver_tests)
    add_test(
        NAME compositor.kwin-pointer-corner-reserver
        COMMAND qindaqt_kwin_pointer_corner_reserver_tests
    )
    set_tests_properties(
        compositor.kwin-pointer-corner-reserver
        PROPERTIES TIMEOUT 20 LABELS "unit;compositor;kwin"
    )
endif()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/ShellVisibilityTests.cmake")

qt_add_executable(
    qindaqt_layout_geometry_tests
    tst_layoutgeometry.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/layoutgeometry.cpp"
)
target_include_directories(
    qindaqt_layout_geometry_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(qindaqt_layout_geometry_tests PRIVATE QindaQt::Core Qt6::Test)
add_test(NAME compositor.layout-geometry COMMAND qindaqt_layout_geometry_tests)

qt_add_executable(
    qindaqt_sloom_menu_endpoint_selector_tests
    tst_sloommenuendpointselector.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/sloommenuendpointselector.cpp"
)
target_include_directories(
    qindaqt_sloom_menu_endpoint_selector_tests
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
)
target_link_libraries(qindaqt_sloom_menu_endpoint_selector_tests PRIVATE Qt6::Core Qt6::Test)
target_compile_features(qindaqt_sloom_menu_endpoint_selector_tests PRIVATE cxx_std_20)
add_test(
    NAME compositor.sloom-menu-endpoint-selector
    COMMAND qindaqt_sloom_menu_endpoint_selector_tests
)

set(_qindaqt_kwin_abi_test_arguments
    -DQINDAQT_KWIN_ABI_MODULE=${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/cmake/QindaQtKWinAbi.cmake
    -DQINDAQT_KWIN_MANIFEST=${CMAKE_CURRENT_LIST_DIR}/../../compositor/upstream/kwin.json
)
add_test(
    NAME compositor.kwin-abi-pin
    COMMAND
        "${CMAKE_COMMAND}"
        ${_qindaqt_kwin_abi_test_arguments}
        -DQINDAQT_KWIN_ABI_VERSION:STRING=6.6.6.1
        -P "${CMAKE_CURRENT_LIST_DIR}/verify_kwin_abi_configuration.cmake"
)
add_test(
    NAME compositor.rejects-conflicting-kwin-abi
    COMMAND
        "${CMAKE_COMMAND}"
        ${_qindaqt_kwin_abi_test_arguments}
        # Stock KWin's own release is not the fork's ABI (ADR-0291).
        -DQINDAQT_KWIN_ABI_VERSION:STRING=6.6.6
        -P "${CMAKE_CURRENT_LIST_DIR}/verify_kwin_abi_configuration.cmake"
)
set_tests_properties(
    compositor.rejects-conflicting-kwin-abi
    PROPERTIES WILL_FAIL TRUE
)

add_test(
    NAME compositor.kwin-plugin-dependency-contract
    COMMAND
        "${CMAKE_COMMAND}"
        -DQINDAQT_SOURCE_DIR=${CMAKE_CURRENT_LIST_DIR}/../..
        -DQINDAQT_TEST_BINARY_ROOT=${CMAKE_CURRENT_BINARY_DIR}/kwin-dependency-contract
        -DQINDAQT_TEST_GENERATOR=${CMAKE_GENERATOR}
        -DQINDAQT_TEST_AUDIO_LIVE_RUNTIME=${QINDAQT_ENABLE_AUDIO_LIVE_RUNTIME_TESTS}
        "-DQINDAQT_TEST_CMAKE_PREFIX_PATH=${_qindaqt_test_cmake_prefix_path}"
        "-DQINDAQT_TEST_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}"
        "-DQINDAQT_TEST_LIBEXECDIR=${KDE_INSTALL_LIBEXECDIR}"
        -P "${CMAKE_CURRENT_LIST_DIR}/verify_kwin_plugin_dependency.cmake"
)
set_tests_properties(
    compositor.kwin-plugin-dependency-contract
    # AGENT-NOTE: 240, not 60. This row runs a full standalone CMake configure
    # of this directory, which takes ~43 s on an idle 3900X - a 60 s budget is
    # a 28% margin, and it duly timed out in a --parallel 10 suite run while
    # passing in 42.6 s on its own. A configure's cost scales with machine
    # load, so give it room rather than re-diagnosing a flake every wave.
    PROPERTIES TIMEOUT 240 LABELS "configuration;compositor"
)

add_test(
    NAME compositor.dbus-contract
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_LIST_DIR}/test_dbus_contract.py"
        "${CMAKE_CURRENT_LIST_DIR}/../../compositor/dbus/org.qindaqt.Compositor1.xml"
        "${CMAKE_CURRENT_LIST_DIR}/../../compositor/dbus/service.json"
)
set_tests_properties(
    compositor.dbus-contract
    PROPERTIES ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1" LABELS unit
)

if(TARGET qindaqt_kwin_input_adapter)
    find_package(KF6GlobalAccel 6.0 REQUIRED CONFIG)
    find_package(QindaQtKWinDecoration 6.6.6.1 EXACT REQUIRED CONFIG)
    find_package(QindaQtKWin 6.6.6.1 EXACT REQUIRED CONFIG)
    qt_add_executable(
        qindaqt_kwin_input_adapter_tests
        tst_kwininputadapter.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/mutationcontrol.cpp"
    )
    target_include_directories(
        qindaqt_kwin_input_adapter_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_input_adapter_tests
        PRIVATE qindaqt_kwin_input_adapter Qt6::Test
    )
    add_test(NAME compositor.kwin-input-adapter COMMAND qindaqt_kwin_input_adapter_tests)

    qt_add_executable(
        qindaqt_kwin_output_inventory_tests
        tst_kwinoutputinventory.cpp
    )
    target_link_libraries(
        qindaqt_kwin_output_inventory_tests
        PRIVATE qindaqt_kwin_output_support Qt6::Test
    )
    add_test(
        NAME compositor.kwin-output-inventory
        COMMAND qindaqt_kwin_output_inventory_tests
    )

    qt_add_executable(
        qindaqt_development_output_protocol_tests
        tst_kwindevelopmentoutputseam.cpp
    )
    target_link_libraries(
        qindaqt_development_output_protocol_tests
        PRIVATE qindaqt_kwin_output_support Qt6::Test
    )
    add_test(
        NAME compositor.development-output-protocol
        COMMAND qindaqt_development_output_protocol_tests
    )

    qt_add_executable(
        qindaqt_hybrid_chrome_pointer_router_tests
        tst_hybridchromepointerrouter.cpp
    )
    target_include_directories(
        qindaqt_hybrid_chrome_pointer_router_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_pointer_router_tests
        PRIVATE qindaqt_hybrid_chrome_pointer_router Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-chrome-pointer-router
        COMMAND qindaqt_hybrid_chrome_pointer_router_tests
    )

    include("${CMAKE_CURRENT_LIST_DIR}/HybridChromeTouchPolicyTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/TouchEdgesTests.cmake")

    qt_add_executable(
        qindaqt_development_input_protocol_tests
        tst_developmentinputprotocol.cpp
    )
    target_link_libraries(
        qindaqt_development_input_protocol_tests
        PRIVATE qindaqt_kwin_development_input Qt6::Test
    )
    add_test(
        NAME compositor.development-input-protocol
        COMMAND qindaqt_development_input_protocol_tests
    )

    qt_add_executable(
        qindaqt_kwin_development_input_injector_tests
        tst_kwindevelopmentinputinjector.cpp
    )
    target_link_libraries(
        qindaqt_kwin_development_input_injector_tests
        PRIVATE qindaqt_kwin_development_input Qt6::Test
    )
    add_test(
        NAME compositor.kwin-development-input-injector
        COMMAND qindaqt_kwin_development_input_injector_tests
    )

    qt_add_executable(
        qindaqt_hybrid_shortcut_manager_tests
        tst_hybridshortcutmanager.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridshortcutmanager.cpp"
    )
    target_compile_features(qindaqt_hybrid_shortcut_manager_tests PRIVATE cxx_std_20)
    target_include_directories(
        qindaqt_hybrid_shortcut_manager_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_shortcut_manager_tests
        PRIVATE KF6::GlobalAccel Qt6::Gui Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-shortcut-manager
        COMMAND qindaqt_hybrid_shortcut_manager_tests
    )
    set_tests_properties(
        compositor.hybrid-shortcut-manager
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_executable(
        qindaqt_member_chrome_visibility_tests
        tst_memberchromevisibilitycontroller.cpp
    )
    target_compile_features(qindaqt_member_chrome_visibility_tests PRIVATE cxx_std_20)
    target_link_libraries(
        qindaqt_member_chrome_visibility_tests
        PRIVATE qindaqt_member_chrome_visibility Qt6::Test
    )
    add_test(
        NAME compositor.member-chrome-visibility
        COMMAND qindaqt_member_chrome_visibility_tests
    )

    qt_add_executable(
        qindaqt_kwin_chrome_manager_tests
        tst_kwinchromemanager.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridstackingorder.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinchromehitrouting.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinchromemanager.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplanlocalizer.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplancomparison.cpp"
    )
    target_include_directories(
        qindaqt_kwin_chrome_manager_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_chrome_manager_tests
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
    add_test(NAME compositor.kwin-chrome-manager COMMAND qindaqt_kwin_chrome_manager_tests)

    qt_add_executable(
        qindaqt_chrome_plan_localizer_tests
        tst_chromeplanlocalizer.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplanlocalizer.cpp"
    )
    target_include_directories(
        qindaqt_chrome_plan_localizer_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_chrome_plan_localizer_tests
        PRIVATE QindaQt::HybridChrome Qt6::Gui Qt6::Test
    )
    qindaqt_enable_warnings(qindaqt_chrome_plan_localizer_tests)
    add_test(NAME compositor.chrome-plan-localizer COMMAND qindaqt_chrome_plan_localizer_tests)
    set_tests_properties(
        compositor.chrome-plan-localizer
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
    set_tests_properties(
        compositor.kwin-chrome-manager
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_executable(
        qindaqt_kwin_chrome_scene_lifecycle_tests
        tst_kwinchromescenelifecycle.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwinchromescenelifecycle.cpp"
    )
    target_include_directories(
        qindaqt_kwin_chrome_scene_lifecycle_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_chrome_scene_lifecycle_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.kwin-chrome-scene-lifecycle
        COMMAND qindaqt_kwin_chrome_scene_lifecycle_tests
    )

    qt_add_executable(
        qindaqt_hybrid_group_stacking_tests
        tst_hybridgroupstacking.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridgroupstackingpolicy.cpp"
    )
    target_compile_features(qindaqt_hybrid_group_stacking_tests PRIVATE cxx_std_20)
    target_include_directories(
        qindaqt_hybrid_group_stacking_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_group_stacking_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-group-stacking
        COMMAND qindaqt_hybrid_group_stacking_tests
    )

    qt_add_executable(
        qindaqt_hybrid_chrome_sync_tests
        tst_hybridchromesync.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridchromesyncscheduler.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridstackingorder.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_chrome_sync_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_sync_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-chrome-sync
        COMMAND qindaqt_hybrid_chrome_sync_tests
    )

    qt_add_executable(
        qindaqt_hybrid_chrome_plan_builder_tests
        tst_hybridchromeplanbuilder.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridchromeplanbuilder.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/chromeplancomparison.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_chrome_plan_builder_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_plan_builder_tests
        PRIVATE
            QindaQt::Core
            QindaQt::HybridChrome
            QindaQt::HybridConstraints
            Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-chrome-plan-builder
        COMMAND qindaqt_hybrid_chrome_plan_builder_tests
    )
    set_tests_properties(
        compositor.hybrid-chrome-plan-builder
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    include("${CMAKE_CURRENT_LIST_DIR}/MemberPolicyTests.cmake")

    qt_add_executable(
        qindaqt_hybrid_chrome_drag_translator_tests
        tst_hybridchromedragtranslator.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridchromedragtranslator.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_chrome_drag_translator_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_drag_translator_tests
        PRIVATE
            QindaQt::Hybrid
        QindaQt::WindowManagement
            QindaQt::HybridChrome
            QindaQt::HybridInput
            Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-chrome-drag-translator
        COMMAND qindaqt_hybrid_chrome_drag_translator_tests
    )

    qt_add_executable(
        qindaqt_hybrid_dock_target_routing_tests
        tst_hybriddocktargetrouting.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybriddocktargetrouting.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_dock_target_routing_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_dock_target_routing_tests
        PRIVATE QindaQt::HybridInput Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-dock-target-routing
        COMMAND qindaqt_hybrid_dock_target_routing_tests
    )

    qt_add_executable(
        qindaqt_hybrid_chrome_exposure_tests
        tst_hybridchromeexposure.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridchromeexposure.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_chrome_exposure_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_exposure_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-chrome-exposure
        COMMAND qindaqt_hybrid_chrome_exposure_tests
    )

    qt_add_executable(
        qindaqt_hybrid_group_context_tests
        tst_hybridgroupcontext.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridgroupcontext.cpp"
    )
    target_compile_features(qindaqt_hybrid_group_context_tests PRIVATE cxx_std_20)
    target_include_directories(
        qindaqt_hybrid_group_context_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_group_context_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-group-context
        COMMAND qindaqt_hybrid_group_context_tests
    )

    qt_add_executable(
        qindaqt_hybrid_window_admission_tests
        tst_hybridwindowadmission.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridwindowadmission.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_window_admission_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_window_admission_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-window-admission
        COMMAND qindaqt_hybrid_window_admission_tests
    )

    qt_add_executable(
        qindaqt_hybrid_container_placement_tests
        tst_hybridcontainerplacement.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerplacement.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainermaximize.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainershade.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerrescue.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridoutputrescue.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridshadestripgeometry.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_container_placement_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_container_placement_tests
        PRIVATE
            QindaQt::Hybrid
        QindaQt::WindowManagement
            QindaQt::HybridChrome
            QindaQt::HybridConstraints
            QindaQt::HybridInput
            Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-container-placement
        COMMAND qindaqt_hybrid_container_placement_tests
    )

    # What happens to a container when the world changes underneath it: an
    # output it lived on is removed, or a gesture it started is refused.
    # Split by behaviour from the placement rows, sharing their fixture.
    qt_add_executable(
        qindaqt_hybrid_container_rescue_tests
        tst_hybridcontainerrescue.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerplacement.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainermaximize.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainershade.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerrescue.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridoutputrescue.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridshadestripgeometry.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_container_rescue_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_container_rescue_tests
        PRIVATE
            QindaQt::Hybrid
        QindaQt::WindowManagement
            QindaQt::HybridChrome
            QindaQt::HybridConstraints
            QindaQt::HybridInput
            Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-container-rescue
        COMMAND qindaqt_hybrid_container_rescue_tests
    )

    include("${CMAKE_CURRENT_LIST_DIR}/ContainerShadeTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/ContainerMaximizeTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/TitleAutoHideTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/SemanticWindowManagementTests.cmake")

    qt_add_executable(
        qindaqt_hybrid_container_appearance_tests
        tst_hybridcontainerappearance.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridcontainerappearance.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_container_appearance_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_container_appearance_tests
        PRIVATE QindaQt::CompositorShellActions Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-container-appearance
        COMMAND qindaqt_hybrid_container_appearance_tests
    )

    qt_add_executable(
        qindaqt_hybrid_shade_controller_tests
        tst_hybridshadecontroller.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridshadecontroller.cpp"
    )
    target_include_directories(
        qindaqt_hybrid_shade_controller_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_shade_controller_tests
        PRIVATE Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-shade-controller
        COMMAND qindaqt_hybrid_shade_controller_tests
    )

    include("${CMAKE_CURRENT_LIST_DIR}/IconifyTests.cmake")

    qt_add_executable(
        qindaqt_hybrid_grouped_geometry_reconciler_tests
        tst_hybridgroupedgeometryreconciler.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridgroupedgeometryreconciler.cpp"
    )
    target_compile_features(
        qindaqt_hybrid_grouped_geometry_reconciler_tests PRIVATE cxx_std_20
    )
    target_include_directories(
        qindaqt_hybrid_grouped_geometry_reconciler_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_grouped_geometry_reconciler_tests
        PRIVATE Qt6::Core Qt6::Test
    )
    add_test(
        NAME compositor.hybrid-grouped-geometry-reconciler
        COMMAND qindaqt_hybrid_grouped_geometry_reconciler_tests
    )

    include("${CMAKE_CURRENT_LIST_DIR}/HybridSceneTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/ChangeBudgetTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/WindowModelIntegrityTests.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/PluginLoadTests.cmake")

    qt_add_executable(
        qindaqt_kwin_dock_preview_tests
        tst_kwindockpreview.cpp
        "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/kwindockpreview.cpp"
    )
    target_include_directories(
        qindaqt_kwin_dock_preview_tests
        PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_dock_preview_tests
        PRIVATE QindaQt::HybridInput Qt6::Widgets Qt6::Test
    )
    add_test(NAME compositor.kwin-dock-preview COMMAND qindaqt_kwin_dock_preview_tests)
    set_tests_properties(
        compositor.kwin-dock-preview
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_executable(
        qindaqt_container_close_prompt_tests
        tst_containercloseprompt.cpp
    )
    target_link_libraries(
        qindaqt_container_close_prompt_tests
        PRIVATE qindaqt_container_close_prompt Qt6::Widgets Qt6::Test
    )
    add_test(
        NAME compositor.container-close-prompt
        COMMAND qindaqt_container_close_prompt_tests
    )
    set_tests_properties(
        compositor.container-close-prompt
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    include("${CMAKE_CURRENT_LIST_DIR}/HybridContextMenuTest.cmake")

    foreach(runtime_test IN ITEMS
            hybridinteractionruntime
            hybridinteractiontranslation
            hybridinteractioncontaineredges
            hybridinteractionpages)
        qt_add_executable(
            qindaqt_${runtime_test}_tests
            "tst_${runtime_test}.cpp"
            hybridinteractionruntime_testfixtures.h
            "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridinteractionruntime.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/hybridinteractionplacement.cpp"
        )
        target_include_directories(
            qindaqt_${runtime_test}_tests
            PRIVATE
                "${CMAKE_CURRENT_LIST_DIR}"
                "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin"
        )
        target_link_libraries(
            qindaqt_${runtime_test}_tests
            PRIVATE QindaQt::Hybrid QindaQt::HybridInput Qt6::Test
        )
        add_test(
            NAME "compositor.${runtime_test}"
            COMMAND qindaqt_${runtime_test}_tests
        )
    endforeach()

    include("${CMAKE_CURRENT_LIST_DIR}/WorkspaceTests.cmake")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/WindowManagementConfigTests.cmake")

include("${CMAKE_CURRENT_LIST_DIR}/TestWarnings.cmake")

if(TARGET Qt6::Quick AND TARGET Qt6::Qml)
qt_add_executable(qindaqt_container_identity_tests
    tst_containeridentity.cpp
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin/containeridentityprojection.h")
target_include_directories(qindaqt_container_identity_tests PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../src/compositor/kwin")
target_compile_definitions(qindaqt_container_identity_tests PRIVATE
    SWITCHER_ROW="${CMAKE_CURRENT_LIST_DIR}/../../data/kwin/tabbox/qindaqt/contents/ui/QindaQtSwitcherRow.qml")
target_link_libraries(qindaqt_container_identity_tests PRIVATE Qt6::Test Qt6::Quick Qt6::Qml)
add_test(NAME compositor.container-identity COMMAND qindaqt_container_identity_tests)
set_tests_properties(compositor.container-identity PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
qindaqt_enable_warnings(qindaqt_container_identity_tests)
endif()

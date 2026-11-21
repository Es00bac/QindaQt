# SPDX-License-Identifier: LGPL-3.0-or-later

# The private Android transport is absent from the legacy bridge-only configure.
# Keep the renderer admission boundary available only with its actual port.
if(TARGET QindaQt::AndroidRuntime)
    include(kwin/android_renderer_evidence.cmake)
endif()

add_library(qindaqt_compositor_bridge STATIC)
add_library(QindaQt::CompositorBridge ALIAS qindaqt_compositor_bridge)

add_library(qindaqt_compositor_shell_actions STATIC
    src/shelltaskfacts.cpp
    src/shelltaskfactscodec.cpp
    src/shellwindowidentity.cpp
    src/shellwindowactions.cpp
    src/containerappearance.cpp
    src/foreignwindowidentity.cpp
    src/steamappidentity.cpp
    src/winelaunchpaths.cpp
    src/peicon.cpp
    src/wineidentitycache.cpp
    src/shellcredentialcache.cpp
    src/windowinventoryaccess.cpp
    src/shellpanelclientpolicy.cpp
)
add_library(QindaQt::CompositorShellActions ALIAS qindaqt_compositor_shell_actions)
target_sources(
    qindaqt_compositor_shell_actions
    PUBLIC
        FILE_SET public_headers
        TYPE HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/compositor/shellwindowactions.h
            include/qindaqt/compositor/shellwindowidentity.h
            include/qindaqt/compositor/shelltaskfacts.h
            include/qindaqt/compositor/containerappearance.h
            include/qindaqt/compositor/foreignwindowidentity.h
            include/qindaqt/compositor/steamappidentity.h
            include/qindaqt/compositor/winelaunchpaths.h
            include/qindaqt/compositor/peicon.h
            include/qindaqt/compositor/wineidentitycache.h
            include/qindaqt/compositor/shellcredentialcache.h
            include/qindaqt/compositor/windowinventoryaccess.h
            include/qindaqt/compositor/shellpanelclientpolicy.h
)
target_compile_features(qindaqt_compositor_shell_actions PUBLIC cxx_std_20)
# Qt6::Gui serves the ADR-0230 PE-icon extraction (QImage decode/encode);
# every parser stays pure and file-free so the policy remains unit-testable.
target_link_libraries(qindaqt_compositor_shell_actions PUBLIC Qt6::Core Qt6::Gui)
set_target_properties(
    qindaqt_compositor_shell_actions
    PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
)
if(COMMAND qindaqt_enable_warnings)
    qindaqt_enable_warnings(qindaqt_compositor_shell_actions)
endif()

target_sources(
    qindaqt_compositor_bridge
    PRIVATE
        src/containercontrolbridge.cpp
        src/controlcodec.cpp
        src/controlendpoint.cpp
        src/operationexecutor.cpp
        src/shellvisibilitysnapshot.cpp
    PUBLIC
        FILE_SET public_headers
        TYPE HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/compositor/containercontrolbridge.h
            include/qindaqt/compositor/controlcodec.h
            include/qindaqt/compositor/controlendpoint.h
            include/qindaqt/compositor/controllimits.h
            include/qindaqt/compositor/controltypes.h
            include/qindaqt/compositor/sceneadapter.h
            include/qindaqt/compositor/shellvisibilitysnapshot.h
)

target_compile_features(qindaqt_compositor_bridge PUBLIC cxx_std_20)
target_link_libraries(
    qindaqt_compositor_bridge
    PUBLIC QindaQt::Core QindaQt::ShellVisibilityProtocol Qt6::Core
)
set_target_properties(
    qindaqt_compositor_bridge
    PROPERTIES
        CXX_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON
)

if(COMMAND qindaqt_enable_warnings)
    qindaqt_enable_warnings(qindaqt_compositor_bridge)
endif()

option(QINDAQT_BUILD_KWIN_PLUGIN "Require and build the release-matched KWin integration plugin" ON)
include(cmake/QindaQtKWinAbi.cmake)
qindaqt_resolve_kwin_abi(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../compositor/upstream/kwin.json"
    _qindaqt_kwin_abi_version
)

if(QINDAQT_BUILD_KWIN_PLUGIN)
    # KWin 6.6 exports Qt6::Widgets in its link interface but its package file
    # does not discover that component itself. Resolve it before importing KWin.
    # AGENT-GUARD: ON is a release contract, not a best-effort request. A build
    # without the exact binary ABI would install a launcher that can never
    # provide QindaQt's compositor service. Packagers must choose explicit OFF
    # when intentionally building only the persistence-neutral bridge.
    find_package(Qt6 6.11 REQUIRED COMPONENTS DBus Widgets)
    find_package(QindaQtKWinDecoration ${_qindaqt_kwin_abi_version} EXACT REQUIRED CONFIG)
    find_package(KF6GlobalAccel 6.0 REQUIRED CONFIG)
    # qindaqt/kwinrc's [QindaQt] group (the windowManagement.* bridge, ADR-0209) is
    # read with KConfig on KWin's own reconfigure signal.
    find_package(KF6Config 6.0 REQUIRED CONFIG)
    # QindaQt's compositor is its own KWin fork, qindaqt-kwin (ADR-0291).
    find_package(QindaQtKWin ${_qindaqt_kwin_abi_version} EXACT REQUIRED CONFIG)
    if(QINDAQT_KWIN_BUILD_ACTIVITIES)
        # The exact fork exposes this only when it was built with Activities.
        find_package(PlasmaActivities 6.6.6 EXACT REQUIRED CONFIG)
    endif()

    add_library(qindaqt_hybrid_chrome_pointer_router STATIC
        kwin/hybridchromepointerrouter.cpp
        kwin/hybridchrometouchpolicy.cpp
        kwin/hybridchrometouchpolicy.h
        kwin/hybridchromepointerrouter.h
        kwin/hybridiconchiprouter.cpp
        kwin/hybridiconchiprouter.h
        kwin/touchedgeactions.cpp
        kwin/touchedgeactions.h
        kwin/pointercorner.cpp
        kwin/pointercorner.h
    )
    target_compile_features(qindaqt_hybrid_chrome_pointer_router PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_hybrid_chrome_pointer_router
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(
        qindaqt_hybrid_chrome_pointer_router
        PUBLIC QindaQt::HybridChrome QindaQt::HybridInput Qt6::Core
    )
    set_target_properties(
        qindaqt_hybrid_chrome_pointer_router
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_hybrid_chrome_pointer_router)
    endif()

    add_library(qindaqt_container_close_prompt STATIC
        kwin/containercloseprompt.cpp
        kwin/containercloseprompt.h
    )
    target_compile_features(qindaqt_container_close_prompt PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_container_close_prompt
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(qindaqt_container_close_prompt PUBLIC Qt6::Widgets)
    set_target_properties(
        qindaqt_container_close_prompt
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_container_close_prompt)
    endif()

    add_library(qindaqt_group_context_menu STATIC
        kwin/kwingroupcontextmenu.cpp
        kwin/kwingroupcontextmenu.h
    )
    target_compile_features(qindaqt_group_context_menu PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_group_context_menu
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(qindaqt_group_context_menu PUBLIC Qt6::Widgets)
    set_target_properties(
        qindaqt_group_context_menu
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_group_context_menu)
    endif()

    add_library(qindaqt_member_chrome_visibility STATIC
        kwin/memberchromevisibilitycontroller.cpp
        kwin/memberchromevisibilitycontroller.h
    )
    target_compile_features(qindaqt_member_chrome_visibility PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_member_chrome_visibility
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(
        qindaqt_member_chrome_visibility
        PUBLIC QindaQt::Hybrid Qt6::Core
    )
    set_target_properties(
        qindaqt_member_chrome_visibility
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_member_chrome_visibility)
    endif()

    add_library(qindaqt_kwin_input_adapter STATIC)
    target_sources(
        qindaqt_kwin_input_adapter
        PRIVATE
            kwin/inputcapabilities.cpp
            kwin/inputcapabilities.h
            kwin/kwininteractionfilter.cpp
            kwin/kwininteractionfilter_touch.cpp
            kwin/kwininteractionfilter_chords.cpp
            kwin/kwininteractionfilter.h
            kwin/minimizedgatherpagerrouter.cpp
            kwin/kwininputadapter.cpp
            kwin/kwininputadapter.h
            kwin/normalizedinputevent.cpp
            kwin/normalizedinputevent.h
    )
    target_compile_features(qindaqt_kwin_input_adapter PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_kwin_input_adapter
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_input_adapter
        PUBLIC
            QindaQtKWin::kwin
            QindaQt::HybridInput
            qindaqt_hybrid_chrome_pointer_router
            Qt6::Core
    )
    set_target_properties(
        qindaqt_kwin_input_adapter
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_kwin_input_adapter)
    endif()

    add_library(qindaqt_kwin_development_input STATIC
        kwin/developmentinputprotocol.cpp
        kwin/developmentinputprotocol.h
        kwin/kwindevelopmentinputinjector.cpp
        kwin/kwindevelopmentinputinjector.h
    )
    target_compile_features(qindaqt_kwin_development_input PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_kwin_development_input
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_development_input
        PUBLIC QindaQt::CompositorBridge QindaQtKWin::kwin Qt6::Core
    )
    set_target_properties(
        qindaqt_kwin_development_input
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_kwin_development_input)
    endif()

    add_library(qindaqt_kwin_output_support STATIC
        kwin/kwindevelopmentoutputseam.cpp
        kwin/kwindevelopmentoutputseam.h
        kwin/kwinoutputinventory.cpp
        kwin/kwinoutputinventory.h
        kwin/kwinoutputmodes.cpp
        kwin/kwinoutputmodes.h
    )
    target_compile_features(qindaqt_kwin_output_support PUBLIC cxx_std_20)
    target_include_directories(
        qindaqt_kwin_output_support
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/kwin"
    )
    target_link_libraries(
        qindaqt_kwin_output_support
        PUBLIC QindaQt::CompositorBridge QindaQtKWin::kwin Qt6::Core
    )
    set_target_properties(
        qindaqt_kwin_output_support
        PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
    )
    if(COMMAND qindaqt_enable_warnings)
        qindaqt_enable_warnings(qindaqt_kwin_output_support)
    endif()

    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
    kcoreaddons_add_plugin(
        qindaqt_compositor
        SOURCES
            kwin/changeratelimiter.cpp
            kwin/changeratelimiter.h
            kwin/coalescedchangenotifier.cpp
            kwin/coalescedchangenotifier.h
            kwin/chromeoverlayraster.cpp
            kwin/chromeoverlayraster.h
            kwin/chromeplancomparison.cpp
            kwin/chromeplancomparison.h
            kwin/containerlifetimeledger.cpp
            kwin/containerlifetimeledger.h
            kwin/foreignidentityresolver.cpp
            kwin/foreignidentityresolver.h
            kwin/hybridactivationpolicy.h
            kwin/hybridoutputrescue.cpp
            kwin/hybridoutputrescue.h
            kwin/kwinhybridactivation.cpp
            kwin/kwinhybridstranded.cpp
            kwin/kwinhybridtitles.cpp
            kwin/kwinrescueoutputs.cpp
            kwin/kwinrescueoutputs.h
            kwin/kwincontrolendpoint.cpp
            kwin/kwincontrolendpoint.h
            kwin/kwinshellvisibilitypublisher.cpp
            kwin/kwinshellvisibilitypublisher.h
            kwin/kwinshellwindowidentity.cpp
            kwin/kwinshellwindowidentity.h
            kwin/sloommenuendpointselector.cpp
            kwin/sloommenuendpointselector.h
            kwin/kwinshelltaskfacts.cpp
            kwin/kwinshelltaskfacts.h
            kwin/kwinshellwindowactions.cpp
            kwin/kwinshellwindowactions.h
            kwin/kwininteractiontargetresolver.cpp
            kwin/kwininteractiontargetresolver.h
            kwin/hybriddocktargetrouting.cpp
            kwin/hybriddocktargetrouting.h
            kwin/hybridchromeexposure.cpp
            kwin/hybridchromeexposure.h
            kwin/hybridgroupcontext.cpp
            kwin/hybridgroupcontext.h
            kwin/hybridwindowadmission.cpp
            kwin/hybridwindowadmission.h
            kwin/hybridshortcutmanager.cpp
            kwin/hybridshortcutmanager.h
            kwin/hybridinteractionruntime.cpp
            kwin/hybridinteractionruntime.h
            kwin/kwinworkspaceuiport.cpp
            kwin/kwinworkspaceuiport.h
            kwin/kwinworkspacecontroller.cpp
            kwin/kwinworkspacecontroller.h
            kwin/kwinhybridworkspaces.cpp
            kwin/kwinhybridworkspacepickers.cpp
            kwin/hybridinteractionplacement.cpp
            kwin/hybridchromedragtranslator.cpp
            kwin/hybridchromedragtranslator.h
            kwin/hybridchromeaccessibility.cpp
            kwin/hybridchromeaccessibility.h
            kwin/hybridchromeaccessibility_p.h
            kwin/hybridchromeaccessibilitymodel.cpp
            kwin/hybridchromeaccessibleinterface.cpp
            kwin/hybridchromeaccessibilityregistry.cpp
            kwin/hybridchromeaccessibilityregistry.h
            kwin/hybridchromesyncscheduler.cpp
            kwin/hybridchromesyncscheduler.h
            kwin/hybridchromeplanbuilder.cpp
            kwin/hybridchromeplanbuilder.h
            kwin/hybridcontainerplacement.cpp
            kwin/hybridcontainermaximize.cpp
            kwin/hybridcontainershade.cpp
            kwin/hybridcontainerrescue.cpp
            kwin/hybridcontainerplacement.h
            kwin/containeridentityprojection.h
            kwin/hybridcontainerappearance.cpp
            kwin/hybridcontainerappearance.h
            kwin/hybridshadecontroller.cpp
            kwin/hybridshadecontroller.h
            kwin/hybridiconifycontroller.cpp
            kwin/hybridiconifycontroller.h
            kwin/hybridtitlewheelroute.h
            kwin/hybridshadestripgeometry.cpp
            kwin/hybridshadestripgeometry.h
            kwin/hybridgroupedgeometryreconciler.cpp
            kwin/hybridgroupedgeometryreconciler.h
            kwin/hybridmemberpolicy.cpp
            kwin/hybridmemberpolicy.h
            kwin/hybridsemanticcommand.cpp
            kwin/hybridsemanticcommand.h
            kwin/hybridshutdownrecovery.cpp
            kwin/hybridshutdownrecovery.h
            kwin/hybridtaskidentitypolicy.cpp
            kwin/hybridtaskidentitypolicy.h
            kwin/hybridtransientpolicy.cpp
            kwin/hybridtransientpolicy.h
            kwin/hybridgroupstackingpolicy.cpp
            kwin/hybridgroupstackingpolicy.h
            kwin/kwinchromemanager.cpp
            kwin/kwinchromemanager.h
            kwin/kwinchromehitrouting.cpp
            kwin/kwinchromescenelifecycle.cpp
            kwin/kwinchromescenelifecycle.h
            kwin/kwinscenechromeoverlay.cpp
            kwin/kwinscenechromeoverlay.h
            kwin/chromeplanlocalizer.cpp
            kwin/chromeplanlocalizer.h
            kwin/kwindockpreview.cpp
            kwin/kwindockpreview.h
            kwin/kwingroupcontextmanager.cpp
            kwin/kwingroupcontextmanager.h
            kwin/kwinhybridplatform.cpp
            kwin/kwinhybridrecovery.cpp
            kwin/kwinhybridreflow.cpp
            kwin/kwinhybridscene.cpp
            kwin/kwinhybridscene.h
            kwin/kwinhybridgroupstacking.cpp
            kwin/kwinhybridgroupstacking.h
            kwin/kwinhybridcontext.cpp
            kwin/kwinhybridcontextmenu.cpp
            kwin/kwinhybridinteraction.cpp
            kwin/kwinhybridmemberchrome.cpp
            kwin/kwinapplicationplacementserver.cpp
            kwin/kwinapplicationplacementserver.h
            kwin/kwinhybridapplicationplacement.cpp
            kwin/kwinwindowmanagementruntime.h
            kwin/kwinwindowmanagementruntime.cpp
            kwin/kwinwindowmanagementscene.cpp
            kwin/kwinwindowmanagementservice.h
            kwin/kwinwindowmanagementservice.cpp
            kwin/kwinhybridwindowmanagement.cpp
            kwin/kwinsemanticwindowplacement.cpp
            kwin/kwinsemanticwindowplacement.h
            kwin/kwinhybridsession.cpp
            kwin/kwinhybridsession.h
            kwin/chromeappearancepalette.cpp
            kwin/chromeappearancepalette.h
            kwin/kwinchromeappearance.cpp
            kwin/kwinchromeappearance.h
            kwin/kwintouchedgereserver.cpp
            kwin/kwintouchedgereserver.h
            kwin/kwinpointercornerreserver.cpp
            kwin/kwinpointercornerreserver.h
            kwin/kwintouchpreferences.cpp
            kwin/kwintouchpreferences.h
            kwin/kwinonscreenkeyboardpolicy.cpp
            kwin/kwinonscreenkeyboardpolicy.h
            kwin/kwinhybridshutdown.cpp
            kwin/kwinhybridshutdown.h
            kwin/kwinhybridtaskidentity.cpp
            kwin/kwinhybridpublicstate.cpp
            kwin/kwinhybridwindowactions.cpp
            kwin/kwinhybridwindowlifecycle.cpp
            kwin/kwinhybridcontainerappearance.cpp
            kwin/kwinhybridshade.cpp
            kwin/kwinhybridiconify.cpp
            kwin/kwinhybridgatheredminimized.cpp
            kwin/minimizedgatherpager.cpp
            kwin/minimizedgatherpager.h
            kwin/minimizedapplicationidentity.cpp
            kwin/minimizedapplicationidentity.h
            kwin/kwinhybridiconifyinput.cpp
            kwin/kwinhybridmodifierchords.cpp
            kwin/kwiniconchippresenter.cpp
            kwin/kwiniconchippresenter.h
            kwin/chrometitlereveal.h
            kwin/titlerevealpolicy.cpp
            kwin/titlerevealpolicy.h
            kwin/titleoverlayinput.h
            kwin/kwinwindowtitleoverlay.cpp
            kwin/kwinwindowtitleoverlay.h
            kwin/kwinmaximizedtitlereveal.cpp
            kwin/kwinmaximizedtitlereveal.h
            kwin/kwinhybridtitlereveal.cpp
            kwin/kwiniconifyplatform.cpp
            kwin/kwiniconifyplatform.h
            kwin/kwinmemberpolicy.cpp
            kwin/kwinmemberpolicy.h
            kwin/kwinmemberpolicyplatform.cpp
            kwin/kwinmemberpolicyplatform.h
            kwin/kwintaskidentitymanager.cpp
            kwin/kwintaskidentitymanager.h
            kwin/kwintransientmanager.cpp
            kwin/kwintransientmanager.h
            kwin/hybridstackingorder.cpp
            kwin/hybridstackingorder.h
            kwin/kwinsceneadapter.cpp
            kwin/kwinsceneadapter.h
            kwin/layoutgeometry.cpp
            kwin/layoutgeometry.h
            kwin/android_native_window_peer.cpp
            kwin/android_native_window_peer.h
            kwin/main.cpp
            kwin/managedwindowregistry.cpp
            kwin/managedwindowregistry.h
            kwin/mutationcontrol.cpp
            kwin/mutationcontrol.h
            kwin/qindaqtkwinplugin.cpp
            kwin/qindaqtkwinplugin.h
            kwin/shellvisibilityrefreshscheduler.cpp
            kwin/shellvisibilityrefreshscheduler.h
            kwin/shellvisibilitywindowadmission.cpp
            kwin/shellvisibilitywindowadmission.h
            kwin/windowmanagementconfig.cpp
            kwin/windowmanagementconfig.h
        INSTALL_NAMESPACE "qindaqt-kwin/plugins"
    )
    target_link_libraries(
        qindaqt_compositor
        PRIVATE
            QindaQt::CompositorBridge
            QindaQt::AndroidRendererEvidence
            QindaQt::DecorationPainter
            QindaQt::CompositorShellActions
            QindaQt::Hybrid
            QindaQt::WindowManagement
            QindaQt::WindowManagementTransport
            QindaQt::WindowManagementGrouping
            QindaQt::ApplicationWindowManagement
            QindaQt::ApplicationWindowProtocol
            PkgConfig::QINDAQT_APP_WM_WAYLAND_SERVER
            QindaQt::HybridChrome
            QindaQt::HybridGather
            QindaQt::HybridConstraints
            QindaQt::HybridInput
            QindaQt::WorkspacesUi
            QindaQt::WorkspacesApps
            QindaQt::AppAppearance
            qindaqt_container_close_prompt
            qindaqt_group_context_menu
            qindaqt_member_chrome_visibility
            qindaqt_kwin_development_input
            qindaqt_kwin_input_adapter
            qindaqt_kwin_output_support
            QindaQtKWinDecoration::KDecoration
            QindaQtKWin::kwin
            QindaQt::CompositorNames
            KF6::ConfigCore
            KF6::GlobalAccel
            Qt6::DBus
            Qt6::Widgets
    )
    if(QINDAQT_KWIN_BUILD_ACTIVITIES)
        target_link_libraries(qindaqt_compositor PRIVATE Plasma::Activities)
    endif()
    target_compile_definitions(
        qindaqt_compositor
        PRIVATE
            QINDAQT_KWIN_ABI_VERSION="${_qindaqt_kwin_abi_version}"
            # ADR-0453: the one executable allowed to own the shell panels.
            QINDAQT_SHELL_EXECUTABLE_PATH="${CMAKE_INSTALL_FULL_BINDIR}/qindaqt-shell"
    )
    if(BUILD_TESTING)
        # Test builds only (packages configure BUILD_TESTING=OFF): lets the
        # production-mode nested proof's probe own the panels (ADR-0453).
        target_compile_definitions(
            qindaqt_compositor
            PRIVATE
                QINDAQT_PRIVATE_SHELL_PANEL_FIXTURE="${CMAKE_BINARY_DIR}/tests/compositor/qindaqt_shell_window_actions_live_probe"
        )
    endif()
    set_target_properties(
        qindaqt_compositor
        PROPERTIES
            CXX_EXTENSIONS OFF
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/qindaqt-kwin/plugins"
            # AGENT-NOTE: KWin scans its plugin namespace for module names,
            # not conventional Unix "lib"-prefixed shared libraries.
            PREFIX ""
    )
    qindaqt_enable_warnings(qindaqt_compositor)
endif()

install(
    TARGETS qindaqt_compositor_shell_actions
    EXPORT QindaQtTargets
    FILE_SET public_headers
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

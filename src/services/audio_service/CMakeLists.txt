# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt6 6.11 REQUIRED COMPONENTS Core DBus)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(WirePlumber REQUIRED IMPORTED_TARGET wireplumber-0.5>=0.5)
# The console realises each matrix send as a libpipewire-module-loopback, which
# needs PipeWire's own module API; WirePlumber wraps the graph but does not
# expose module loading (ADR-0173).
pkg_check_modules(PipeWire REQUIRED IMPORTED_TARGET libpipewire-0.3>=1.0)

# ADR0361: release tooling owns these pins after independent dependency
# qualification. Ordinary builds retain the existing isolated-client route;
# no runtime preference or environment can turn on borrowed-Core sends.
option(QINDAQT_AUDIO_ADMITTED_SENDS "Enable qualified owned console sends" OFF)
foreach(pin IN ITEMS PIPEWIRE_ATOM CORE_FILE CORE_SHA256 MODULE_FILE MODULE_SHA256)
    set(QINDAQT_AUDIO_SEND_${pin} "" CACHE STRING "Release-owned Audio1 send ${pin}")
endforeach()
if(QINDAQT_AUDIO_ADMITTED_SENDS)
    if(NOT QINDAQT_AUDIO_SEND_PIPEWIRE_ATOM STREQUAL "=media-video/pipewire-1.6.8-r1::qindaqt")
        message(FATAL_ERROR "Admitted sends require exact qualified PipeWire1.6.8-r1::qindaqt")
    endif()
    foreach(pin IN ITEMS CORE_FILE MODULE_FILE)
        if(NOT QINDAQT_AUDIO_SEND_${pin} MATCHES "^/[a-zA-Z0-9_./+-]+$")
            message(FATAL_ERROR "Admitted sends require a canonical release ${pin}")
        endif()
    endforeach()
    foreach(pin IN ITEMS CORE_SHA256 MODULE_SHA256)
        string(LENGTH "${QINDAQT_AUDIO_SEND_${pin}}" digest_length)
        if(NOT digest_length EQUAL 64 OR NOT QINDAQT_AUDIO_SEND_${pin} MATCHES "^[0-9a-f]+$")
            message(FATAL_ERROR "Admitted sends require a release SHA256 ${pin}")
        endif()
    endforeach()
endif()
configure_file(src/wireplumber_send_policy.h.in wireplumber_send_policy.h @ONLY)

# The recorder (ADR-0184) writes FLAC and WAV through libsndfile.
pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)

qt_add_library(qindaqt_audio_service STATIC)
add_library(QindaQt::AudioService ALIAS qindaqt_audio_service)

target_sources(
    qindaqt_audio_service
    PRIVATE
        src/audio_operation_admission.cpp
        src/audio_operation_admission_p.h
        src/audio_operation_coordinator.cpp
        src/audio_service_object.cpp
        src/audio_service_object_p.h
        src/resident_audio_service.cpp
        src/audio_console_operations.cpp
        src/audio_console_binding.cpp
        src/audio_vban_operations.cpp
        src/audio_latency_operations.cpp
        src/latency_policy.cpp
        src/latency_policy_p.h
        src/latency_store.cpp
        src/wireplumber_latency.cpp
        src/wireplumber_latency_p.h
        src/wireplumber_worker_latency.cpp
        src/console_endpoints.cpp
        src/console_endpoints_p.h
        src/console_model.cpp
        src/console_document.cpp
        src/console_routing_gain.cpp
        src/console_routing_gain_p.h
        src/console_send_admission.cpp
        src/console_send_admission_p.h
        src/console_send_reconciler.cpp
        src/console_send_reconciler_p.h
        src/wireplumber_send_nodes.cpp
        src/wireplumber_send_nodes_p.h
        src/wireplumber_context_core.cpp
        src/wireplumber_context_core_p.h
        src/wireplumber_send_image.cpp
        src/wireplumber_send_image_p.h
        src/console_store.cpp
        src/macro_store.cpp
        src/preset_store.cpp
        src/wireplumber_audio_backend.cpp
        src/wireplumber_graph.cpp
        src/wireplumber_graph_lookup.cpp
        src/wireplumber_volume.cpp
        src/wireplumber_volume_p.h
        src/wireplumber_meters.cpp
        src/wireplumber_meters_p.h
        src/wireplumber_audio_buffer_p.h
        src/module_refusals.cpp
        src/module_refusals_p.h
        src/wireplumber_processing.cpp
        src/wireplumber_processing_p.h
        src/wireplumber_routing.cpp
        src/wireplumber_routing_p.h
        src/wireplumber_graph_p.h
        src/wireplumber_worker.cpp
        src/wireplumber_worker_core.cpp
        src/wireplumber_worker_endpoints.cpp
        src/wireplumber_worker_metering.cpp
        src/wireplumber_worker_modules.cpp
        src/wireplumber_worker_processing.cpp
        src/wireplumber_worker_recording.cpp
        src/wireplumber_worker_vban.cpp
        src/wireplumber_vban.cpp
        src/wireplumber_vban_p.h
        src/vban_packet.cpp
        src/vban_store.cpp
        src/vban_packet_p.h
        src/wireplumber_recorder.cpp
        src/wireplumber_recorder_p.h
        src/wireplumber_worker_operations.cpp
        src/wireplumber_worker_routing.cpp
        src/wireplumber_worker_owned_sends.cpp
        src/wireplumber_worker_p.h
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/qindaqt/services/audio_service/audio_backend.h
            include/qindaqt/services/audio_service/console_model.h
            include/qindaqt/services/audio_service/console_store.h
            include/qindaqt/services/audio_service/macro_store.h
            include/qindaqt/services/audio_service/preset_store.h
            include/qindaqt/services/audio_service/vban_store.h
            include/qindaqt/services/audio_service/latency_store.h
            include/qindaqt/services/audio_service/audio_operation_coordinator.h
            include/qindaqt/services/audio_service/resident_audio_service.h
            include/qindaqt/services/audio_service/wireplumber_audio_backend.h
)
target_link_libraries(
    qindaqt_audio_service
    PUBLIC QindaQt::AudioProtocol Qt6::Core Qt6::DBus
    PRIVATE PkgConfig::WirePlumber PkgConfig::PipeWire PkgConfig::SNDFILE Threads::Threads ${CMAKE_DL_LIBS}
)
target_include_directories(qindaqt_audio_service PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_compile_features(qindaqt_audio_service PUBLIC cxx_std_20)
target_compile_definitions(qindaqt_audio_service PRIVATE QT_NO_KEYWORDS)
set_target_properties(qindaqt_audio_service PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_audio_service)

install(
    TARGETS qindaqt_audio_service
    EXPORT QindaQtTargets
    FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

qt_add_executable(qindaqt-audio-service app/main.cpp)
target_link_libraries(
    qindaqt-audio-service PRIVATE QindaQt::AudioService QindaQt::ServiceWatchdog Qt6::Core Qt6::DBus
)
target_compile_definitions(
    qindaqt-audio-service PRIVATE QINDAQT_VERSION="${PROJECT_VERSION}"
)
set_target_properties(qindaqt-audio-service PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt-audio-service)

configure_file(
    data/org.qindaqt.Audio1.service.in
    "${CMAKE_CURRENT_BINARY_DIR}/org.qindaqt.Audio1.service"
    @ONLY
)
configure_file(
    data/qindaqt-audio-service.service.in
    "${CMAKE_CURRENT_BINARY_DIR}/qindaqt-audio-service.service"
    @ONLY
)

install(TARGETS qindaqt-audio-service RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/org.qindaqt.Audio1.service"
    DESTINATION "${KDE_INSTALL_DBUSSERVICEDIR}"
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/qindaqt-audio-service.service"
    DESTINATION "${KDE_INSTALL_SYSTEMDUSERUNITDIR}"
)
install(
    FILES data/org.qindaqt.Audio1.xml
    DESTINATION "${CMAKE_INSTALL_DATADIR}/dbus-1/interfaces"
)

# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(
    qindaqt_audio_service_tests
    tst_audio_service.cpp
    support/fake_audio_backend.h
)
target_link_libraries(
    qindaqt_audio_service_tests PRIVATE QindaQt::AudioService Qt6::DBus Qt6::Test
)
target_compile_definitions(
    qindaqt_audio_service_tests
    PRIVATE
        QINDAQT_AUDIO_SERVICE_UNIT_TEMPLATE="${CMAKE_SOURCE_DIR}/src/services/audio_service/data/qindaqt-audio-service.service.in"
)
qindaqt_enable_warnings(qindaqt_audio_service_tests)
add_test(NAME qindaqt.audio-service COMMAND qindaqt_audio_service_tests)
set_tests_properties(qindaqt.audio-service PROPERTIES LABELS "service;audio")

# The console's own state (ADR-0173). Split from the service row by failure
# mode: pure model logic with no backend, no bus and no daemon.
qt_add_executable(qindaqt_audio_console_binding_tests tst_audio_console_binding.cpp)
target_link_libraries(
    qindaqt_audio_console_binding_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_console_binding_tests)
add_test(NAME qindaqt.audio-console-binding COMMAND qindaqt_audio_console_binding_tests)
set_tests_properties(qindaqt.audio-console-binding PROPERTIES LABELS "audio;service")

qt_add_executable(qindaqt_audio_processing_tests tst_wireplumber_processing.cpp)
target_link_libraries(
    qindaqt_audio_processing_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_processing_tests)
add_test(NAME qindaqt.audio-processing COMMAND qindaqt_audio_processing_tests)
set_tests_properties(qindaqt.audio-processing PROPERTIES LABELS "audio;service;pure")

# The worker's refused-module memory: a refusal is retried when its
# declaration changes, never on every graph rebuild. Pure policy.
qt_add_executable(qindaqt_audio_module_refusals_tests tst_module_refusals.cpp)
target_include_directories(qindaqt_audio_module_refusals_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
target_link_libraries(
    qindaqt_audio_module_refusals_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_module_refusals_tests)
add_test(NAME qindaqt.audio-module-refusals COMMAND qindaqt_audio_module_refusals_tests)
set_tests_properties(qindaqt.audio-module-refusals PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_console_endpoints_tests tst_console_endpoints.cpp)
target_link_libraries(
    qindaqt_audio_console_endpoints_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_console_endpoints_tests)
add_test(NAME qindaqt.audio-console-endpoints COMMAND qindaqt_audio_console_endpoints_tests)
set_tests_properties(qindaqt.audio-console-endpoints PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_vban_packet_tests tst_vban_packet.cpp)
target_link_libraries(
    qindaqt_audio_vban_packet_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_vban_packet_tests)
add_test(NAME qindaqt.audio-vban-packet COMMAND qindaqt_audio_vban_packet_tests)
set_tests_properties(qindaqt.audio-vban-packet PROPERTIES LABELS "audio;service;pure")

# Per-device latency offsets (ADR-0288): store, pure policy and coordinator
# operation, with no daemon and no bus.
qt_add_executable(qindaqt_audio_latency_offsets_tests tst_latency_offsets.cpp)
target_link_libraries(
    qindaqt_audio_latency_offsets_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_latency_offsets_tests)
add_test(NAME qindaqt.audio-latency-offsets COMMAND qindaqt_audio_latency_offsets_tests)
set_tests_properties(qindaqt.audio-latency-offsets PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_vban_store_tests tst_vban_store.cpp)
target_link_libraries(
    qindaqt_audio_vban_store_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_vban_store_tests)
add_test(NAME qindaqt.audio-vban-store COMMAND qindaqt_audio_vban_store_tests)
set_tests_properties(qindaqt.audio-vban-store PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_macro_store_tests tst_macro_store.cpp)
target_link_libraries(
    qindaqt_audio_macro_store_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_macro_store_tests)
add_test(NAME qindaqt.audio-macro-store COMMAND qindaqt_audio_macro_store_tests)
set_tests_properties(qindaqt.audio-macro-store PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_preset_store_tests tst_preset_store.cpp)
target_link_libraries(
    qindaqt_audio_preset_store_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_preset_store_tests)
add_test(NAME qindaqt.audio-preset-store COMMAND qindaqt_audio_preset_store_tests)
set_tests_properties(qindaqt.audio-preset-store PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_console_store_tests tst_console_store.cpp)
target_link_libraries(
    qindaqt_audio_console_store_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_console_store_tests)
add_test(NAME qindaqt.audio-console-store COMMAND qindaqt_audio_console_store_tests)
set_tests_properties(qindaqt.audio-console-store PROPERTIES LABELS "audio;service;pure")

qt_add_executable(qindaqt_audio_console_model_tests tst_console_model.cpp)
target_link_libraries(
    qindaqt_audio_console_model_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_console_model_tests)
add_test(NAME qindaqt.audio-console-model COMMAND qindaqt_audio_console_model_tests)
set_tests_properties(qindaqt.audio-console-model PROPERTIES LABELS "service;audio")

# The loopback argument shape (ADR-0173). Pure string construction, so it needs
# no daemon; the point is that a malformed module argument is invisible at
# runtime and must be caught here.
qt_add_executable(qindaqt_audio_routing_tests tst_wireplumber_routing.cpp)
target_link_libraries(
    qindaqt_audio_routing_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_routing_tests)
add_test(NAME qindaqt.audio-routing COMMAND qindaqt_audio_routing_tests)
set_tests_properties(qindaqt.audio-routing PROPERTIES LABELS "service;audio")

# Manual, read-only mapper diagnostic. Never registered as a CTest and never
# constructs a Worker/backend (which would realise saved console state).
find_package(PkgConfig REQUIRED)
pkg_check_modules(WirePlumberObserver REQUIRED IMPORTED_TARGET wireplumber-0.5>=0.5)
qt_add_executable(qindaqt_audio_graph_observer audio_graph_observer.cpp)
target_include_directories(qindaqt_audio_graph_observer PRIVATE
    ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
target_link_libraries(qindaqt_audio_graph_observer PRIVATE
    QindaQt::AudioService PkgConfig::WirePlumberObserver)
target_compile_definitions(qindaqt_audio_graph_observer PRIVATE QT_NO_KEYWORDS)
qindaqt_enable_warnings(qindaqt_audio_graph_observer)

qt_add_executable(qindaqt_audio_channel_projection_tests tst_wireplumber_channel_projection.cpp)
target_include_directories(qindaqt_audio_channel_projection_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
target_compile_definitions(qindaqt_audio_channel_projection_tests PRIVATE QT_NO_KEYWORDS)
target_link_libraries(qindaqt_audio_channel_projection_tests PRIVATE
    QindaQt::AudioService Qt6::Test PkgConfig::WirePlumberObserver)
qindaqt_enable_warnings(qindaqt_audio_channel_projection_tests)
add_test(NAME qindaqt.audio-channel-projection COMMAND qindaqt_audio_channel_projection_tests)
set_tests_properties(qindaqt.audio-channel-projection PROPERTIES LABELS "audio;service;pure")

# ADR0361 private math and producer/instance/serial admission are separate
# failure modes. These do not open a graph or claim startup/PCM qualification.
foreach(row IN ITEMS routing_gain send_admission send_reconciler)
    qt_add_executable(qindaqt_audio_console_${row}_tests tst_console_${row}.cpp)
    target_include_directories(qindaqt_audio_console_${row}_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
    target_link_libraries(qindaqt_audio_console_${row}_tests PRIVATE
        QindaQt::AudioService Qt6::Test)
    qindaqt_enable_warnings(qindaqt_audio_console_${row}_tests)
    add_test(NAME qindaqt.audio-console-${row} COMMAND qindaqt_audio_console_${row}_tests)
    set_tests_properties(qindaqt.audio-console-${row} PROPERTIES LABELS "audio;service;pure")
endforeach()

# Public Audio1 server/client round trip with graph-free admitted send policy.
# Only a fresh private D-Bus daemon is started; no PipeWire or host graph access.
qt_add_executable(qindaqt_audio_console_send_public_tests tst_console_send_public.cpp)
target_include_directories(qindaqt_audio_console_send_public_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
target_link_libraries(qindaqt_audio_console_send_public_tests PRIVATE
    QindaQt::AudioService QindaQt::AudioClient Qt6::Test)
qindaqt_enable_warnings(qindaqt_audio_console_send_public_tests)
add_test(NAME qindaqt.audio-console-send-public COMMAND qindaqt_audio_console_send_public_tests)
set_tests_properties(qindaqt.audio-console-send-public PROPERTIES
    LABELS "audio;service;private-bus" TIMEOUT 20 RUN_SERIAL TRUE)

# A duplicate Audio1 beside a live sibling reports NameAlreadyOwned, so the
# process exits 0 instead of looping through Restart=on-failure.
qt_add_executable(qindaqt_audio_service_name_ownership_tests tst_audio_service_name_ownership.cpp
    support/fake_audio_backend.h)
target_link_libraries(qindaqt_audio_service_name_ownership_tests PRIVATE
    QindaQt::AudioService Qt6::DBus Qt6::Test)
qindaqt_enable_warnings(qindaqt_audio_service_name_ownership_tests)
add_test(NAME qindaqt.audio-service-name-ownership COMMAND qindaqt_audio_service_name_ownership_tests)
set_tests_properties(qindaqt.audio-service-name-ownership PROPERTIES
    LABELS "audio;service;private-bus" TIMEOUT 20)

# The existing operation regression stays old-API-compatible; the separate
# declaration contract uses the new stage fields and pure codec/coordinator.
foreach(row IN ITEMS gain_republication gain_declaration)
    qt_add_executable(qindaqt_audio_console_${row}_tests tst_console_${row}.cpp)
    target_link_libraries(qindaqt_audio_console_${row}_tests PRIVATE
        QindaQt::AudioService Qt6::Test)
    qindaqt_enable_warnings(qindaqt_audio_console_${row}_tests)
    add_test(NAME qindaqt.audio-console-${row} COMMAND qindaqt_audio_console_${row}_tests)
    set_tests_properties(qindaqt.audio-console-${row} PROPERTIES LABELS "audio;service;pure")
endforeach()

# Source-authorable prospective native contract; opt in only when the manager
# grants the private experiment lane. It does not require pw-cat or touch host
# hardware and must not silently run in ordinary package/plugin gate jobs.
option(QINDAQT_ENABLE_AUDIO_GAIN_EXPERIMENT "Build private console gain experiment" OFF)
if(QINDAQT_ENABLE_AUDIO_GAIN_EXPERIMENT)
    set(QINDAQT_AUDIO_GAIN_SOURCE_ROOT "${CMAKE_SOURCE_DIR}")
    include("${CMAKE_CURRENT_LIST_DIR}/console_gain_experiment/targets.cmake")
endif()

# AGENT-GUARD: This defaults ON for broad build jobs. The pinned native plugin
# lane disables only these process-launching rows because Gentoo's official
# binhost has no PipeWire `extra` variant providing pw-cat.
if(NOT QINDAQT_ENABLE_AUDIO_LIVE_RUNTIME_TESTS)
    return()
endif()

find_program(QINDAQT_PIPEWIRE_EXECUTABLE NAMES pipewire REQUIRED)
find_program(QINDAQT_WIREPLUMBER_EXECUTABLE NAMES wireplumber REQUIRED)
find_program(QINDAQT_PW_CLI_EXECUTABLE NAMES pw-cli REQUIRED)
find_program(QINDAQT_PW_CAT_EXECUTABLE NAMES pw-cat REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(WirePlumberTest REQUIRED IMPORTED_TARGET wireplumber-0.5>=0.5)
find_file(
    QINDAQT_PIPEWIRE_TEST_CONFIG
    NAMES pipewire.conf
    PATHS /usr/share /usr/local/share
    PATH_SUFFIXES pipewire
    REQUIRED
)

qt_add_executable(qindaqt_audio_wireplumber_runtime_tests tst_wireplumber_runtime.cpp)
target_link_libraries(
    qindaqt_audio_wireplumber_runtime_tests
    PRIVATE QindaQt::AudioService Qt6::Test
)
target_compile_definitions(
    qindaqt_audio_wireplumber_runtime_tests
    PRIVATE
        QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
        QINDAQT_WIREPLUMBER_EXECUTABLE="${QINDAQT_WIREPLUMBER_EXECUTABLE}"
        QINDAQT_PW_CLI_EXECUTABLE="${QINDAQT_PW_CLI_EXECUTABLE}"
        QINDAQT_PW_CAT_EXECUTABLE="${QINDAQT_PW_CAT_EXECUTABLE}"
        QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}"
)
qindaqt_enable_warnings(qindaqt_audio_wireplumber_runtime_tests)
add_test(
    NAME qindaqt.audio-wireplumber-runtime
    COMMAND qindaqt_audio_wireplumber_runtime_tests
)
set_tests_properties(
    qindaqt.audio-wireplumber-runtime
    PROPERTIES
        LABELS "service;audio;wireplumber;isolated-runtime"
        TIMEOUT 120
        RUN_SERIAL TRUE
)

# Latency offsets against a private PipeWire (ADR-0288): an ALSA "null" PCM
# sink carries the same node Props a hardware sink does.
qt_add_executable(qindaqt_audio_wireplumber_latency_runtime_tests
                  tst_wireplumber_latency_runtime.cpp)
target_link_libraries(
    qindaqt_audio_wireplumber_latency_runtime_tests
    PRIVATE QindaQt::AudioService Qt6::Test
)
target_compile_definitions(
    qindaqt_audio_wireplumber_latency_runtime_tests
    PRIVATE
        QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
        QINDAQT_WIREPLUMBER_EXECUTABLE="${QINDAQT_WIREPLUMBER_EXECUTABLE}"
        QINDAQT_PW_CLI_EXECUTABLE="${QINDAQT_PW_CLI_EXECUTABLE}"
        QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}"
)
qindaqt_enable_warnings(qindaqt_audio_wireplumber_latency_runtime_tests)
add_test(
    NAME qindaqt.audio-wireplumber-latency-runtime
    COMMAND qindaqt_audio_wireplumber_latency_runtime_tests
)
set_tests_properties(
    qindaqt.audio-wireplumber-latency-runtime
    PROPERTIES
        LABELS "service;audio;wireplumber;isolated-runtime"
        TIMEOUT 120
        RUN_SERIAL TRUE
)

# Refused graph declarations under client-stream churn: the real backend and
# coordinator in process, short pw-cat clients against a private graph. The
# rack row bounds heap growth; the refusal row bounds retries and warnings;
# the recovery row destroys a virtual strip's sink and requires it back.
pkg_get_variable(QINDAQT_PIPEWIRE_MODULE_DIR libpipewire-0.3 moduledir)
foreach(row IN ITEMS rack_churn refusal_churn endpoint_recovery meter_visibility)
    qt_add_executable(qindaqt_audio_wireplumber_${row}_tests
        tst_wireplumber_${row}.cpp
        support/private_audio_churn.cpp
        support/private_audio_churn.h)
    target_link_libraries(qindaqt_audio_wireplumber_${row}_tests
        PRIVATE QindaQt::AudioService Qt6::Test)
    target_compile_definitions(qindaqt_audio_wireplumber_${row}_tests PRIVATE
        QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
        QINDAQT_WIREPLUMBER_EXECUTABLE="${QINDAQT_WIREPLUMBER_EXECUTABLE}"
        QINDAQT_PW_CLI_EXECUTABLE="${QINDAQT_PW_CLI_EXECUTABLE}"
        QINDAQT_PW_CAT_EXECUTABLE="${QINDAQT_PW_CAT_EXECUTABLE}"
        QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}"
        QINDAQT_PIPEWIRE_MODULE_DIR="${QINDAQT_PIPEWIRE_MODULE_DIR}")
    qindaqt_enable_warnings(qindaqt_audio_wireplumber_${row}_tests)
    string(REPLACE "_" "-" name "${row}")
    add_test(NAME qindaqt.audio-wireplumber-${name}
        COMMAND qindaqt_audio_wireplumber_${row}_tests)
    set_tests_properties(qindaqt.audio-wireplumber-${name} PROPERTIES
        LABELS "service;audio;wireplumber;isolated-runtime" TIMEOUT 120 RUN_SERIAL TRUE)
endforeach()

set_tests_properties(qindaqt.audio-wireplumber-endpoint-recovery
    qindaqt.audio-wireplumber-meter-visibility PROPERTIES TIMEOUT 30)

qt_add_executable(qindaqt_audio_buffer_tests tst_audio_buffer.cpp)
target_include_directories(qindaqt_audio_buffer_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/services/audio_service/src)
target_link_libraries(qindaqt_audio_buffer_tests PRIVATE Qt6::Test PkgConfig::WirePlumberObserver)
qindaqt_enable_warnings(qindaqt_audio_buffer_tests)
add_test(NAME qindaqt.audio-buffer COMMAND qindaqt_audio_buffer_tests)
set_tests_properties(qindaqt.audio-buffer PROPERTIES LABELS "audio;service;pure" TIMEOUT 10)

qt_add_executable(
    qindaqt_audio_wireplumber_reset_lifecycle_tests
    tst_wireplumber_reset_lifecycle.cpp
)
target_include_directories(
    qindaqt_audio_wireplumber_reset_lifecycle_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/src/services/audio_service/src
)
target_link_libraries(
    qindaqt_audio_wireplumber_reset_lifecycle_tests
    PRIVATE
        QindaQt::AudioService
        PkgConfig::WirePlumberTest
        Threads::Threads
        Qt6::Test
)
target_compile_definitions(
    qindaqt_audio_wireplumber_reset_lifecycle_tests
    PRIVATE
        QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
        QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}"
        QT_NO_KEYWORDS
)
qindaqt_enable_warnings(qindaqt_audio_wireplumber_reset_lifecycle_tests)
add_test(
    NAME qindaqt.audio-wireplumber-reset-lifecycle
    COMMAND qindaqt_audio_wireplumber_reset_lifecycle_tests
)
set_tests_properties(
    qindaqt.audio-wireplumber-reset-lifecycle
    PROPERTIES
        LABELS "service;audio;wireplumber;isolated-runtime"
        TIMEOUT 45
        RUN_SERIAL TRUE
)

# A10a: two independently managed audio adapters in a private PipeWire graph.
find_program(QINDAQT_PW_LINK_EXECUTABLE NAMES pw-link REQUIRED)
find_program(QINDAQT_PW_METADATA_EXECUTABLE NAMES pw-metadata REQUIRED)
qt_add_executable(qindaqt_audio_vban_peer_runtime_tests tst_vban_peer_runtime.cpp)
target_link_libraries(
    qindaqt_audio_vban_peer_runtime_tests
    PRIVATE QindaQt::AudioService Qt6::Test
)
target_compile_definitions(
    qindaqt_audio_vban_peer_runtime_tests
    PRIVATE
        QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
        QINDAQT_WIREPLUMBER_EXECUTABLE="${QINDAQT_WIREPLUMBER_EXECUTABLE}"
        QINDAQT_PW_CLI_EXECUTABLE="${QINDAQT_PW_CLI_EXECUTABLE}"
        QINDAQT_PW_LINK_EXECUTABLE="${QINDAQT_PW_LINK_EXECUTABLE}"
        QINDAQT_PW_METADATA_EXECUTABLE="${QINDAQT_PW_METADATA_EXECUTABLE}"
        QINDAQT_PW_CAT_EXECUTABLE="${QINDAQT_PW_CAT_EXECUTABLE}"
        QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}"
)
qindaqt_enable_warnings(qindaqt_audio_vban_peer_runtime_tests)
add_test(NAME qindaqt.audio-vban-peer-runtime COMMAND qindaqt_audio_vban_peer_runtime_tests)
set_tests_properties(
    qindaqt.audio-vban-peer-runtime
    PROPERTIES LABELS "service;audio;wireplumber;isolated-runtime"
               TIMEOUT 60 RUN_SERIAL TRUE
)

qt_add_executable(qindaqt_audio_vban_operations_tests tst_vban_operations.cpp)
target_link_libraries(
    qindaqt_audio_vban_operations_tests PRIVATE QindaQt::AudioService Qt6::Test
)
qindaqt_enable_warnings(qindaqt_audio_vban_operations_tests)
add_test(NAME qindaqt.audio-vban-operations COMMAND qindaqt_audio_vban_operations_tests)
set_tests_properties(qindaqt.audio-vban-operations PROPERTIES LABELS "audio;service;pure")

# Manual two-machine private graph/PCM harness. Not a CTest: it needs a second host.
qt_add_executable(qindaqt_audio_vban_peer_crosshost_smoke tst_vban_peer_crosshost.cpp)
target_link_libraries(qindaqt_audio_vban_peer_crosshost_smoke PRIVATE QindaQt::AudioService)
target_compile_definitions(qindaqt_audio_vban_peer_crosshost_smoke PRIVATE
    QINDAQT_PIPEWIRE_EXECUTABLE="${QINDAQT_PIPEWIRE_EXECUTABLE}"
    QINDAQT_WIREPLUMBER_EXECUTABLE="${QINDAQT_WIREPLUMBER_EXECUTABLE}"
    QINDAQT_PW_CLI_EXECUTABLE="${QINDAQT_PW_CLI_EXECUTABLE}"
    QINDAQT_PW_LINK_EXECUTABLE="${QINDAQT_PW_LINK_EXECUTABLE}"
    QINDAQT_PW_CAT_EXECUTABLE="${QINDAQT_PW_CAT_EXECUTABLE}"
    QINDAQT_PIPEWIRE_TEST_CONFIG="${QINDAQT_PIPEWIRE_TEST_CONFIG}")
qindaqt_enable_warnings(qindaqt_audio_vban_peer_crosshost_smoke)

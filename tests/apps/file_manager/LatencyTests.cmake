# SPDX-License-Identifier: GPL-3.0-or-later

# Opt-in folder-open latency benchmark (not a ctest): prints per-stage timings
# of opening generated and given folders through the model and Main.qml.
qt_add_executable(qindaqt_file_manager_folder_open_bench bench_folder_open.cpp)
target_link_libraries(qindaqt_file_manager_folder_open_bench PRIVATE
    qindaqt_file_manager_support Qt6::Quick Qt6::Test)
target_include_directories(qindaqt_file_manager_folder_open_bench PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(qindaqt_file_manager_folder_open_bench PRIVATE cxx_std_20)
target_compile_definitions(qindaqt_file_manager_folder_open_bench PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
# Built only on request: `ninja qindaqt_file_manager_folder_open_bench`.
set_target_properties(qindaqt_file_manager_folder_open_bench PROPERTIES EXCLUDE_FROM_ALL ON)

# ADR-0451: off-thread local listing, generation fencing, one marshal per
# change and the Columns cache -- all counted, never timed.
qindaqt_add_file_manager_test(qindaqt_file_manager_listing_latency_tests
    tst_listing_latency.cpp qindaqt.file-manager-listing-latency)

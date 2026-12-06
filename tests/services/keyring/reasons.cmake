# SPDX-License-Identifier: GPL-3.0-or-later
# Declared reasons, agent recognition and qindaqt-keyringctl (ADR-0467).
# Included once from CMakeLists.txt so these rows stay one additive block.
qt_add_executable(tst_keyring_reason_registry tst_reason_registry.cpp)
target_include_directories(tst_keyring_reason_registry PRIVATE "${PROJECT_SOURCE_DIR}/src/services/keyring/daemon")
target_link_libraries(tst_keyring_reason_registry PRIVATE qindaqt_keyring_service Qt6::Test)
qindaqt_enable_warnings(tst_keyring_reason_registry)
add_test(NAME keyring_reason_registry COMMAND tst_keyring_reason_registry)
set_tests_properties(keyring_reason_registry PROPERTIES ENVIRONMENT "QT_FATAL_WARNINGS=1" TIMEOUT 30)

qt_add_executable(tst_keyringctl_options tst_keyringctl_options.cpp
    "${PROJECT_SOURCE_DIR}/src/services/keyring/ctl/options.cpp")
target_include_directories(tst_keyringctl_options PRIVATE "${PROJECT_SOURCE_DIR}/src/services/keyring/ctl")
target_link_libraries(tst_keyringctl_options PRIVATE Qt6::Core Qt6::Test)
qindaqt_enable_warnings(tst_keyringctl_options)
add_test(NAME keyringctl_options COMMAND tst_keyringctl_options)
set_tests_properties(keyringctl_options PROPERTIES ENVIRONMENT "QT_FATAL_WARNINGS=1" TIMEOUT 30)

# Private-bus rows: a real daemon with the scripted prompt helper, never the live bus.
add_test(NAME keyring_declared_reasons COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_declared_reasons.py" "$<TARGET_FILE:qindaqt-keyring>")
add_test(NAME keyringctl_commands COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_keyringctl.py" "$<TARGET_FILE:qindaqt-keyring>" "$<TARGET_FILE:qindaqt-keyringctl>")
set_tests_properties(keyring_declared_reasons keyringctl_commands PROPERTIES TIMEOUT 120 LABELS "keyring;dbus;private-fixture")

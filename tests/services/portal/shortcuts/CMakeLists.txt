# SPDX-License-Identifier: GPL-3.0-or-later
qt_add_executable(qindaqt_portal_shortcuts_policy_tests tst_shortcut_policy.cpp)
target_link_libraries(qindaqt_portal_shortcuts_policy_tests PRIVATE QindaQt::PortalShortcutsPolicy Qt6::Test)
qindaqt_enable_warnings(qindaqt_portal_shortcuts_policy_tests)
add_test(NAME qindaqt.portal-shortcuts-policy COMMAND qindaqt_portal_shortcuts_policy_tests)
set_tests_properties(qindaqt.portal-shortcuts-policy PROPERTIES LABELS "portal;shortcuts" TIMEOUT 30)

qt_add_executable(qindaqt_portal_shortcuts_approval_tests tst_shortcut_approval.cpp)
target_link_libraries(qindaqt_portal_shortcuts_approval_tests PRIVATE QindaQt::PortalShortcutsPolicy Qt6::Test)
qindaqt_enable_warnings(qindaqt_portal_shortcuts_approval_tests)
add_test(NAME qindaqt.portal-shortcuts-approval COMMAND qindaqt_portal_shortcuts_approval_tests)
set_tests_properties(qindaqt.portal-shortcuts-approval PROPERTIES LABELS "portal;shortcuts" TIMEOUT 30)

# Real adaptor/registry/session lifetimes against injected authority, store
# and editor fakes. private-bus.conf has no service directories, so a gate can
# never activate the user's real PermissionStore, frontend or compositor.
foreach(gate IN ITEMS lifetime remembered)
    qt_add_executable(qindaqt_portal_shortcuts_${gate}_tests
        tst_shortcut_${gate}.cpp shortcut_portal_fixture.h)
    target_link_libraries(qindaqt_portal_shortcuts_${gate}_tests PRIVATE QindaQt::PortalShortcuts Qt6::Test)
    qindaqt_enable_warnings(qindaqt_portal_shortcuts_${gate}_tests)
    add_test(NAME qindaqt.portal-shortcuts-${gate}
        COMMAND "${QINDAQT_PORTAL_DBUS_RUN_SESSION_EXECUTABLE}"
            --config-file=${CMAKE_CURRENT_SOURCE_DIR}/private-bus.conf --
            $<TARGET_FILE:qindaqt_portal_shortcuts_${gate}_tests>)
    set_tests_properties(qindaqt.portal-shortcuts-${gate} PROPERTIES
        LABELS "portal;shortcuts;dbus" TIMEOUT 30
        ENVIRONMENT "DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent")
endforeach()

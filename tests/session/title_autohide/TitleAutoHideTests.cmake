# SPDX-License-Identifier: GPL-3.0-or-later
#
# AGENT-CONTRACT: included from tests/session/CMakeLists.txt inside the block
# that already requires QINDAQT_DBUS_RUN_SESSION, QINDAQT_KWIN_WAYLAND,
# QINDAQT_XDPYINFO and QINDAQT_XWAYLAND and defines _qindaqt_test_plugin_root.
# The nested rows prove auto-hidden maximized title bars (ADR-0463) with
# captured private-compositor pixels, real presses and wheel notches through
# the development input device, and the option travelling a real Settings1;
# see docs/wiki/architecture/hybrid-chrome.md ("Auto-hidden maximized title
# bars").

function(qindaqt_add_title_autohide_test flow scenario)
    set(test_name "compositor.title-autohide.${flow}.${scenario}")
    add_test(
        NAME "${test_name}"
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_LIST_DIR}/run_title_autohide.py"
            --launcher "$<TARGET_FILE:qindaqt-wm>"
            --plugin-root "${_qindaqt_test_plugin_root}"
            --kwin "${QINDAQT_KWIN_WAYLAND}"
            --scenario "${PROJECT_SOURCE_DIR}/tests/scenarios/${scenario}.json"
            --flow "${flow}"
            --settings-service "$<TARGET_FILE:qindaqt-settings-service>"
            --settings-schema-dir "${PROJECT_SOURCE_DIR}/data/settings"
            # Kept short: the private bus socket path must fit the Unix limit.
            --output-root "${CMAKE_BINARY_DIR}/sv"
    )
    set_tests_properties(
        "${test_name}"
        PROPERTIES
            TIMEOUT 480
            SKIP_RETURN_CODE 77
            RUN_SERIAL TRUE
            LABELS "integration;compositor;hybrid;title-autohide;pixels;settings"
    )
endfunction()

if(TARGET qindaqt-settings-service)
    qindaqt_add_title_autohide_test(window single-1080p)
    qindaqt_add_title_autohide_test(window single-1440p-125)
    qindaqt_add_title_autohide_test(container single-1080p)
endif()

# SPDX-License-Identifier: GPL-3.0-or-later
#
# ADR-0445: no QindaQt session unit may end up permanently dead, and every
# resident service must be restarted when it hangs.
#
# Invoked as   cmake -DSOURCE_ROOT=<repo> -P check_unit_recovery_policy.cmake
# or, to check one file (the negative fixtures)
#              cmake -DUNIT_FILE=<file> -DUNIT_KIND=<watchdog|restart> -P ...
#              cmake -DMAIN_FILE=<file> -P ...   (a service main.cpp)
#              cmake -DSHELL_MAIN_FILE=<file> -P ...   (qindaqt-shell's main.cpp)
#
# Why each rule exists:
#  - systemd parks a unit in "failed" for good after DefaultStartLimitBurst (5)
#    starts in DefaultStartLimitIntervalSec (10 s). RestartSec=1s crash-loops at
#    startup reach that in about six seconds, and nothing restarts the unit
#    afterwards, so a service that crashed while the machine was under memory
#    pressure stayed dead until the next login.
#  - Restart=on-failure alone never fires for a process that is alive but hung.
#    WatchdogSec= plus the service's keep-alive ping turns that into a restart.
#  - A WatchdogSec= whose binary never pings kills a healthy service every
#    interval, so the unit and the program are checked together.
#  - The same holds for the shell: qindaqt-session aborts a shell that stops
#    pinging its liveness channel, so a shell that never pings would be aborted
#    after the startup grace. The supervisor's switch and the shell's ping are
#    checked together.

if(NOT DEFINED UNIT_FILE AND NOT DEFINED MAIN_FILE AND NOT DEFINED SHELL_MAIN_FILE
   AND NOT DEFINED SOURCE_ROOT)
    message(FATAL_ERROR "SOURCE_ROOT, UNIT_FILE, MAIN_FILE or SHELL_MAIN_FILE is required")
endif()

set(failures "")

function(qindaqt_fail message)
    set(failures "${failures}\n  - ${message}" PARENT_SCOPE)
endfunction()

# A unit file line, anchored. CMake regexes have no multiline flag, so every
# match is "start of text or newline, key, end of text or newline".
function(qindaqt_unit_value text key out)
    string(REGEX MATCH "(^|\n)${key}=([^\n]*)" matched "${text}")
    if(matched)
        set(${out} "${CMAKE_MATCH_2}" PARENT_SCOPE)
    else()
        set(${out} "" PARENT_SCOPE)
    endif()
endfunction()

function(qindaqt_seconds value out)
    # "30s", "30", or unitless; everything this policy needs is whole seconds.
    if(value MATCHES "^([0-9]+)(s|)$")
        set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    else()
        set(${out} "" PARENT_SCOPE)
    endif()
endfunction()

function(qindaqt_check_unit unit_path kind)
    file(READ "${unit_path}" text)
    set(label "${unit_path}")
    if(DEFINED SOURCE_ROOT)
        file(RELATIVE_PATH label "${SOURCE_ROOT}" "${unit_path}")
    endif()

    qindaqt_unit_value("${text}" "Restart" restart)
    if(NOT restart STREQUAL "on-failure" AND NOT restart STREQUAL "always")
        qindaqt_fail("${label}: Restart= must be on-failure or always (is '${restart}')")
    endif()

    qindaqt_unit_value("${text}" "StartLimitIntervalSec" interval)
    if(NOT interval STREQUAL "0")
        qindaqt_fail("${label}: StartLimitIntervalSec=0 is required so a crash loop is paced, never permanent (is '${interval}')")
    endif()
    qindaqt_unit_value("${text}" "StartLimitBurst" burst)
    if(NOT burst STREQUAL "")
        qindaqt_fail("${label}: StartLimitBurst is meaningless with StartLimitIntervalSec=0; remove it")
    endif()

    qindaqt_unit_value("${text}" "RestartSec" restart_sec)
    qindaqt_seconds("${restart_sec}" restart_sec_value)
    if(restart_sec_value STREQUAL "" OR restart_sec_value LESS 1)
        qindaqt_fail("${label}: RestartSec= must be a whole number of seconds of at least 1 (is '${restart_sec}')")
    endif()
    qindaqt_unit_value("${text}" "RestartSteps" steps)
    if(NOT steps MATCHES "^[1-9][0-9]*$")
        qindaqt_fail("${label}: RestartSteps= must be a positive integer (is '${steps}')")
    endif()
    qindaqt_unit_value("${text}" "RestartMaxDelaySec" max_delay)
    qindaqt_seconds("${max_delay}" max_delay_value)
    if(max_delay_value STREQUAL "" OR max_delay_value LESS 10 OR max_delay_value GREATER 60)
        qindaqt_fail("${label}: RestartMaxDelaySec= must be 10s..60s so recovery is bounded (is '${max_delay}')")
    endif()

    qindaqt_unit_value("${text}" "WatchdogSec" watchdog)
    if(kind STREQUAL "watchdog")
        qindaqt_seconds("${watchdog}" watchdog_value)
        # >= 30 s so a loaded host never kills a healthy service; <= 120 s so a
        # hang is not left standing for minutes.
        if(watchdog_value STREQUAL "" OR watchdog_value LESS 30 OR watchdog_value GREATER 120)
            qindaqt_fail("${label}: WatchdogSec= must be 30s..120s (is '${watchdog}')")
        endif()
        qindaqt_unit_value("${text}" "NotifyAccess" notify)
        if(NOT notify STREQUAL "main")
            qindaqt_fail("${label}: NotifyAccess=main is required with WatchdogSec= (is '${notify}')")
        endif()
    elseif(NOT watchdog STREQUAL "")
        qindaqt_fail("${label}: WatchdogSec= is set but this unit's program is not registered as pinging; register it as a watchdog unit")
    endif()
    set(failures "${failures}" PARENT_SCOPE)
endfunction()

# A service main must end with a FAILURE status when its session bus is lost.
# Exit 0 is "finished" to systemd, so Restart=on-failure left the unit stopped
# (2026-10-22: clipboard, network and Bluetooth stayed stopped after the bus
# daemon was killed, until an external script started them).
function(qindaqt_check_service_main main_file label require_helper)
    file(READ "${main_file}" main_text)
    if(require_helper AND NOT main_text MATCHES "exitOnBusLoss\\(")
        qindaqt_fail("${label}: must end with a failure status when its bus is lost (ServiceWatchdog::exitOnBusLoss)")
    endif()
    if(main_text MATCHES "Disconnected[^;]*SLOT\\(quit\\(\\)\\)")
        qindaqt_fail("${label}: Disconnected is connected to quit(), which exits 0; use ServiceWatchdog::exitOnBusLoss so the manager restarts the service")
    endif()
    set(failures "${failures}" PARENT_SCOPE)
endfunction()

# qindaqt-shell must ping the supervisor's liveness descriptor from its GUI
# thread (ADR-0445); otherwise a supervisor that watches it would abort a healthy
# shell, and a shell without the ping could never be recovered from a hang.
function(qindaqt_check_shell_main main_file label)
    file(READ "${main_file}" main_text)
    if(NOT main_text MATCHES "SystemdWatchdog::engageOnDescriptor\\(" OR NOT main_text MATCHES "livenessDescriptor")
        qindaqt_fail("${label}: the shell must ping the supervisor's liveness descriptor (SystemdWatchdog::engageOnDescriptor with options.livenessDescriptor); a hung shell would never be restarted")
    endif()
    set(failures "${failures}" PARENT_SCOPE)
endfunction()

# --- single-file mode: the negative fixtures ---------------------------------
if(DEFINED SHELL_MAIN_FILE)
    qindaqt_check_shell_main("${SHELL_MAIN_FILE}" "${SHELL_MAIN_FILE}")
    if(failures)
        message(FATAL_ERROR "unit recovery policy violations:${failures}")
    endif()
    return()
endif()
if(DEFINED MAIN_FILE)
    qindaqt_check_service_main("${MAIN_FILE}" "${MAIN_FILE}" TRUE)
    if(failures)
        message(FATAL_ERROR "unit recovery policy violations:${failures}")
    endif()
    return()
endif()
if(DEFINED UNIT_FILE)
    qindaqt_check_unit("${UNIT_FILE}" "${UNIT_KIND}")
    if(failures)
        message(FATAL_ERROR "unit recovery policy violations:${failures}")
    endif()
    return()
endif()

# --- whole-tree mode ---------------------------------------------------------
# unit template | program source that must ping | its CMakeLists.txt
set(watchdog_units
    "src/services/audio_service/data/qindaqt-audio-service.service.in|src/services/audio_service/app/main.cpp|src/services/audio_service/CMakeLists.txt"
    "src/services/display_service/data/qindaqt-display-service.service.in|src/services/display_runtime/app/main.cpp|src/services/display_runtime/CMakeLists.txt"
    "src/services/clipboard_service/data/qindaqt-clipboard-host.service.in|src/services/clipboard_service/app/main.cpp|src/services/clipboard_service/CMakeLists.txt"
    "src/services/network_manager_adapter/data/qindaqt-network-service.service.in|src/services/network_manager_adapter/app/main.cpp|src/services/network_manager_adapter/CMakeLists.txt"
    "src/services/bluetooth_service/data/qindaqt-bluetooth-service.service.in|src/services/bluetooth_service/app/main.cpp|src/services/bluetooth_service/CMakeLists.txt"
    "src/services/power_service/data/qindaqt-power-service.service.in|src/services/power_service/app/main.cpp|src/services/power_service/CMakeLists.txt"
    "src/services/settings_service/data/qindaqt-settings-service.service.in|src/services/settings_service/src/main.cpp|src/services/settings_service/CMakeLists.txt"
    "src/services/night_light/data/qindaqt-night-light-service.service.in|src/services/night_light/app/main.cpp|src/services/night_light/CMakeLists.txt"
    "src/services/portal/data/xdg-desktop-portal-qindaqt.service.in|src/services/portal/app/main.cpp|src/services/portal/CMakeLists.txt"
)
# Restart-forever only: no keep-alive ping yet.
set(restart_only_units
    # QindaLink keeps a shared adb server alive across restarts (KillMode=process).
    "src/services/link_service/data/qindaqt-link-service.service.in"
    # Activation-started Secret Service; the PAM-started instance below is separate.
    "src/services/keyring/data/qindaqt-keyring.service.in"
)
# Deliberately outside the policy, each with its reason.
set(exempt_units
    # On-demand privileged helper; Restart=no with no [Install] is its sandbox contract.
    "src/services/bluetooth_radio_helper/data/qindaqt-bluetooth-radio-helper.service.in"
    # Started and restarted by qindaqt-session (a unit WantedBy=graphical-session.target would never start).
    "src/services/xembed_tray_proxy/data/qindaqt-xembed-tray-proxy.service.in"
    # Trusted system-started keyring: BindsTo=user@UID, Restart=no by design (ADR-0296).
    "src/services/keyring/pam/qindaqt-keyring@.service.in"
)

# Every resident service (and the session-owned children that share the pattern)
# must end with a FAILURE status when its session bus is lost. Exit 0 is
# "finished" to systemd, so Restart=on-failure left the unit stopped.
set(bus_loss_programs
    src/services/audio_service/app/main.cpp
    src/services/display_runtime/app/main.cpp
    src/services/clipboard_service/app/main.cpp
    src/services/network_manager_adapter/app/main.cpp
    src/services/bluetooth_service/app/main.cpp
    src/services/power_service/app/main.cpp
    src/services/settings_service/src/main.cpp
    src/services/night_light/app/main.cpp
    src/services/portal/app/main.cpp
    src/services/link_service/app/main.cpp
    src/services/xembed_tray_proxy/app/main.cpp
    src/services/network_secret_agent/app/main.cpp
    # Session-owned residents that talk only over the session bus.
    src/services/notification_host/app/main.cpp
    src/session/desktop_controls/app/main.cpp
)
foreach(program IN LISTS bus_loss_programs)
    qindaqt_check_service_main("${SOURCE_ROOT}/${program}" "${program}" TRUE)
endforeach()
# ... and no service main may bring the old quit() pattern back.
file(GLOB service_mains "${SOURCE_ROOT}/src/services/*/app/main.cpp"
     "${SOURCE_ROOT}/src/services/*/src/main.cpp")
foreach(main_file IN LISTS service_mains)
    file(RELATIVE_PATH shown "${SOURCE_ROOT}" "${main_file}")
    qindaqt_check_service_main("${main_file}" "${shown}" FALSE)
endforeach()

# The shell side of the hang detection: it pings, and the session turns the
# watch on. Either alone is a defect (a watched shell that never pings is aborted
# after the startup grace; a pinging shell nobody watches stays hung).
qindaqt_check_shell_main("${SOURCE_ROOT}/src/shell/runtime/main.cpp" "src/shell/runtime/main.cpp")
file(READ "${SOURCE_ROOT}/src/shell/CMakeLists.txt" shell_cmake_text)
if(NOT shell_cmake_text MATCHES "QindaQt::ServiceWatchdog")
    qindaqt_fail("src/shell/CMakeLists.txt: qindaqt-shell does not link QindaQt::ServiceWatchdog")
endif()
file(READ "${SOURCE_ROOT}/src/session_supervisor/app/main.cpp" session_main_text)
if(NOT session_main_text MATCHES "shellLiveness\\.enabled")
    qindaqt_fail("src/session_supervisor/app/main.cpp: qindaqt-session never enables the shell liveness check (ADR-0445)")
endif()

set(registered "")
foreach(entry IN LISTS watchdog_units)
    string(REPLACE "|" ";" fields "${entry}")
    list(GET fields 0 unit)
    list(GET fields 1 program)
    list(GET fields 2 cmake_file)
    list(APPEND registered "${unit}")
    qindaqt_check_unit("${SOURCE_ROOT}/${unit}" watchdog)
    file(READ "${SOURCE_ROOT}/${program}" program_text)
    if(NOT program_text MATCHES "SystemdWatchdog::engage\\(")
        qindaqt_fail("${program}: ${unit} sets WatchdogSec= but the program never calls SystemdWatchdog::engage(); systemd would kill it every interval")
    endif()
    file(READ "${SOURCE_ROOT}/${cmake_file}" cmake_text)
    if(NOT cmake_text MATCHES "QindaQt::ServiceWatchdog")
        qindaqt_fail("${cmake_file}: the service executable does not link QindaQt::ServiceWatchdog")
    endif()
endforeach()
foreach(unit IN LISTS restart_only_units)
    list(APPEND registered "${unit}")
    qindaqt_check_unit("${SOURCE_ROOT}/${unit}" restart)
endforeach()
list(APPEND registered ${exempt_units})

# A new unit must be classified on purpose, not inherit systemd's defaults.
# AGENT-NOTE: every session unit template lives under src/services. The walk is
# bounded to that tree because a cold, busy disk takes longer than a short test
# timeout to enumerate all of src; qindaqt.session-child-startup still walks the
# whole tree for the activation rule.
file(GLOB_RECURSE all_units RELATIVE "${SOURCE_ROOT}" "${SOURCE_ROOT}/src/services/*.service.in")
foreach(unit IN LISTS all_units)
    if(unit MATCHES "/org\\.[^/]*\\.service\\.in$")
        continue() # D-Bus activation descriptors, not systemd units.
    endif()
    if(NOT unit IN_LIST registered)
        qindaqt_fail("${unit}: new systemd unit; add it to watchdog_units, restart_only_units or exempt_units in check_unit_recovery_policy.cmake")
    endif()
endforeach()
foreach(unit IN LISTS registered)
    if(NOT EXISTS "${SOURCE_ROOT}/${unit}")
        qindaqt_fail("${unit}: registered but missing; update check_unit_recovery_policy.cmake")
    endif()
endforeach()

if(failures)
    message(FATAL_ERROR "unit recovery policy violations:${failures}")
endif()
message(STATUS "unit recovery policy holds for ${registered}")

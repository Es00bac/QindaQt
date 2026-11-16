# SPDX-License-Identifier: GPL-3.0-or-later
#
# AGENT-GUARD: every shell QML file that uses the `Tokens.` singleton must
# import QindaQt.Tokens. Qt Quick Test does not fail on the resulting
# "ReferenceError: Tokens is not defined" binding errors (it only logs them),
# and the tests/shell/qml/imports double does not make `Tokens` global, so a
# missing import shipped in desktop r56 (NotificationCenterApplet.qml) with
# every test green. This static scan is the gate; see ADR-0458.

if(NOT DEFINED QINDAQT_SOURCE_DIR)
    message(FATAL_ERROR "QINDAQT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE qml_files "${QINDAQT_SOURCE_DIR}/src/shell/*.qml"
                            "${QINDAQT_SOURCE_DIR}/src/shell_surface/*.qml"
                            "${QINDAQT_SOURCE_DIR}/src/screensaver_runtime/*.qml")
set(missing "")
set(checked 0)
foreach(file IN LISTS qml_files)
    file(READ "${file}" text)
    # Drop line comments so prose mentioning Tokens. does not count as a use.
    string(REGEX REPLACE "//[^\n]*" "" code "${text}")
    if(code MATCHES "(^|[^A-Za-z0-9_.])Tokens\\.")
        math(EXPR checked "${checked} + 1")
        if(NOT code MATCHES "import[ \t]+QindaQt\\.Tokens[ \t]+[0-9]")
            list(APPEND missing "${file}")
        endif()
    endif()
endforeach()

if(checked EQUAL 0)
    message(FATAL_ERROR "No QML file using Tokens. was found; the scan is broken")
endif()
if(missing)
    string(REPLACE ";" "\n  " missing_text "${missing}")
    message(FATAL_ERROR
        "QML files use Tokens. without 'import QindaQt.Tokens 1.0':\n  ${missing_text}")
endif()
message(STATUS "${checked} QML files using Tokens. all import QindaQt.Tokens")

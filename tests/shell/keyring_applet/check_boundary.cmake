# SPDX-License-Identifier: GPL-3.0-or-later

# ADR-0467 "Top-bar indicator": the Keyring applet reaches the keyring only
# through the KeyringClient seam. Everything D-Bus lives in the Secret Service
# adapter files; the controller, presentation and QML may not touch it, may not
# start processes (Open Passwords & Keys goes through the injected Settings
# launcher), may not carry text entry, and may never name a secret operation.
if(NOT DEFINED SOURCE_ROOT)
    message(FATAL_ERROR "Missing SOURCE_ROOT")
endif()

set(applet_root "${SOURCE_ROOT}/src/shell/keyring_applet")
file(GLOB_RECURSE all_cpp "${applet_root}/*.cpp" "${applet_root}/*.h")
file(GLOB qml_sources "${applet_root}/qml/*.qml")
if(all_cpp STREQUAL "" OR qml_sources STREQUAL "")
    message(FATAL_ERROR "Keyring applet sources were not found under ${applet_root}")
endif()

# 1. The adapter is the only D-Bus code; the rest must not reach it.
set(adapter_files secret_service_wire secret_service_status_reader
                  secret_service_operation secret_service_keyring_client)
set(seam_cpp)
foreach(source IN LISTS all_cpp)
    set(is_adapter FALSE)
    foreach(stem IN LISTS adapter_files)
        if(source MATCHES "/${stem}\\.(cpp|h)$")
            set(is_adapter TRUE)
        endif()
    endforeach()
    if(NOT is_adapter)
        list(APPEND seam_cpp "${source}")
    endif()
endforeach()
set(forbidden_seam "QDBus" "QtDBus" "org.freedesktop" "QProcess" "startDetached" "secret_service_")
foreach(source IN LISTS seam_cpp)
    file(READ "${source}" contents)
    foreach(token IN LISTS forbidden_seam)
        string(FIND "${contents}" "${token}" hit)
        if(NOT hit EQUAL -1)
            message(FATAL_ERROR "${source} must not reference '${token}'")
        endif()
    endforeach()
endforeach()

# 2. Nothing in the applet names a secret-bearing call. Status, Lock, Unlock
# and the prompt are all it ever sends.
set(forbidden_secret "GetSecret" "SetSecret" "CreateItem" "SearchItems" "OpenSession"
                     "CreateCollection" "DeleteItemWithPrompt" "ChangePassword"
                     "ReadSecretWithPrompt")
foreach(source IN LISTS all_cpp)
    file(READ "${source}" contents)
    foreach(token IN LISTS forbidden_secret)
        string(FIND "${contents}" "${token}" hit)
        if(NOT hit EQUAL -1)
            message(FATAL_ERROR "${source} must not reference '${token}'")
        endif()
    endforeach()
endforeach()

# 3. QML: presentation only.
set(forbidden_qml "TextField" "TextInput" "TextEdit" "echoMode" "PasswordField" "import QtDBus"
                  "Qt.createQmlObject" "Qt.openUrlExternally")
foreach(source IN LISTS qml_sources)
    file(READ "${source}" contents)
    foreach(token IN LISTS forbidden_qml)
        string(FIND "${contents}" "${token}" hit)
        if(NOT hit EQUAL -1)
            message(FATAL_ERROR "${source} must not contain '${token}'")
        endif()
    endforeach()
endforeach()

# 4. The controller sends the fixed reason through the typed client call and
# nothing else, and never forwards QML-supplied text as the reason.
file(READ "${applet_root}/src/keyring_applet_controller.cpp" controller)
foreach(required IN ITEMS "m_client->lockAll()" "m_client->unlockDefault(unlockReason())")
    string(FIND "${controller}" "${required}" hit)
    if(hit EQUAL -1)
        message(FATAL_ERROR "keyring_applet_controller.cpp lacks typed call ${required}")
    endif()
endforeach()
file(READ "${applet_root}/src/keyring_applet_controller.h" controller_header)
string(FIND "${controller_header}" "Q_INVOKABLE void unlock();" unlock_signature)
if(unlock_signature EQUAL -1)
    message(FATAL_ERROR "unlock() must take no argument: the reason is fixed in C++")
endif()

# 5. The runtime and the pure library must not link the transport.
file(READ "${applet_root}/CMakeLists.txt" cmake_text)
string(REGEX MATCH "target_link_libraries\\([ \t\r\n]*qindaqt_shell_keyring_applet_runtime[^)]*\\)"
       runtime_block "${cmake_text}")
if(runtime_block STREQUAL "")
    message(FATAL_ERROR "Could not find the keyring applet runtime link block")
endif()
string(FIND "${runtime_block}" "DBus" dbus_in_runtime)
string(FIND "${runtime_block}" "SecretService" adapter_in_runtime)
if(NOT dbus_in_runtime EQUAL -1 OR NOT adapter_in_runtime EQUAL -1)
    message(FATAL_ERROR "The keyring applet runtime target must not link D-Bus or the adapter")
endif()

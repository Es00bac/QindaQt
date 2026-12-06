# SPDX-License-Identifier: GPL-3.0-or-later
# OpenSSL 3.2 introduced Argon2; runtime provider availability fails closed.
# Static public storage/import targets cross sibling test scopes. Promote this
# imported dependency rather than leaving Qt's dependency scan with a missing target.
find_package(OpenSSL 3.2 REQUIRED GLOBAL COMPONENTS Crypto)
add_library(qindaqt_keyring_storage STATIC
    src/secure_buffer.cpp src/crypto.cpp src/format.cpp
    src/atomic_file.cpp src/collection_store.cpp)
add_library(QindaQt::KeyringStorage ALIAS qindaqt_keyring_storage)
target_include_directories(qindaqt_keyring_storage PUBLIC include)
target_link_libraries(qindaqt_keyring_storage PRIVATE OpenSSL::Crypto)
target_compile_features(qindaqt_keyring_storage PUBLIC cxx_std_20)
set_target_properties(qindaqt_keyring_storage PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
if(COMMAND qindaqt_enable_warnings)
    qindaqt_enable_warnings(qindaqt_keyring_storage)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core DBus)
# Owning one-time catalog adapter: consumers never read/write the private schema.
add_library(qindaqt_keyring_import_store STATIC daemon/private_directory.cpp daemon/keyring_backup.cpp
    daemon/collection_repository.cpp daemon/collection_consolidation.cpp daemon/collection_import_transaction.cpp
    import/collection_import_catalog.cpp)
add_library(QindaQt::KeyringImportStore ALIAS qindaqt_keyring_import_store)
target_link_libraries(qindaqt_keyring_import_store PUBLIC QindaQt::KeyringStorage Qt6::Core
    PRIVATE QindaQt::KeyringProtocol Qt6::DBus OpenSSL::Crypto)
qindaqt_enable_warnings(qindaqt_keyring_import_store)

add_library(qindaqt_keyring_service STATIC
    daemon/requester_identity.cpp
    daemon/session_crypto.cpp daemon/secret_service.cpp daemon/service_methods.cpp
    daemon/control_server.cpp daemon/item_methods.cpp daemon/properties.cpp daemon/prompts.cpp daemon/process_prompt_provider.cpp daemon/session_display_binding.cpp daemon/native_item_methods.cpp daemon/native_consolidation_methods.cpp daemon/prompt_password_change.cpp daemon/portal_methods.cpp daemon/metadata_receipts.cpp
    daemon/automatic_merge.cpp daemon/login_adoption.cpp daemon/login_password_adoption.cpp)
target_link_libraries(qindaqt_keyring_service PUBLIC QindaQt::KeyringStorage QindaQt::KeyringProtocol Qt6::Core Qt6::DBus PRIVATE QindaQt::KeyringImportStore OpenSSL::Crypto QindaQt::CompositorNames QindaQt::SecretPortalPolicy)
target_include_directories(qindaqt_keyring_service PRIVATE daemon)
qt_add_resources(qindaqt_keyring_service keyring_api PREFIX "/keyring" BASE data FILES data/api.xml)
qt_add_executable(qindaqt-keyring app/main.cpp)
target_link_libraries(qindaqt-keyring PRIVATE qindaqt_keyring_service)
target_compile_definitions(qindaqt-keyring PRIVATE QINDAQT_KEYRING_PROMPT_PATH="${CMAKE_INSTALL_FULL_BINDIR}/qindaqt-keyring-prompt"
    QINDAQT_KEYRING_PAM_HELPER_PATH="${KDE_INSTALL_FULL_LIBEXECDIR}/qindaqt-keyring-pam-helper")
qindaqt_enable_warnings(qindaqt_keyring_service)
qindaqt_enable_warnings(qindaqt-keyring)

if(TARGET QindaQt::AuthenticationOverlay)
    add_subdirectory(prompt)
endif()

install(TARGETS qindaqt-keyring RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT QindaQtKeyring)
foreach(unit qindaqt-keyring.service org.freedesktop.secrets.service org.qindaqt.Keyring1.service)
    configure_file("data/${unit}.in" "${CMAKE_CURRENT_BINARY_DIR}/${unit}" @ONLY)
endforeach()
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qindaqt-keyring.service" data/qindaqt-keyring.socket
    DESTINATION "${KDE_INSTALL_SYSTEMDUSERUNITDIR}" COMPONENT QindaQtKeyring)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.freedesktop.secrets.service"
    "${CMAKE_CURRENT_BINARY_DIR}/org.qindaqt.Keyring1.service"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/dbus-1/services" COMPONENT QindaQtKeyring)

add_subdirectory(pam)

# Shared ordinary identity boundary; this daemon retains session selection,
# legacy activation compatibility and the screen-lock disclosure policy. It no
# longer observes idle or reads Settings1 (ADR-0467 "Never times out").
target_link_libraries(qindaqt_keyring_service PUBLIC QindaQt::CompositorAttachment)

target_sources(qindaqt_keyring_service PRIVATE daemon/lock_policy.h daemon/lock_policy.cpp)
# AGENT-GUARD: daemon/lock_policy.h includes the session-lock-state header and
# reaches app/main.cpp and tst_keyring_lock_policy through resident_lock_policy.h.
# PUBLIC keeps it on that target's include path instead of an installed
# copy (ADR-0388).
target_link_libraries(qindaqt_keyring_service PUBLIC QindaQt::SessionLockState)

target_sources(qindaqt_keyring_service PRIVATE daemon/resident_lock_policy.h daemon/resident_lock_policy.cpp)

# Legacy platform transport is confined to the one-time compatibility reader.
add_library(qindaqt_keyring_import_policy STATIC import/legacy_snapshot_plan.cpp)
add_library(QindaQt::KeyringImportPolicy ALIAS qindaqt_keyring_import_policy)
target_link_libraries(qindaqt_keyring_import_policy PUBLIC QindaQt::KeyringStorage Qt6::Core PRIVATE QindaQt::SecretPortalPolicy)
qindaqt_enable_warnings(qindaqt_keyring_import_policy)
find_package(PkgConfig REQUIRED)
pkg_check_modules(QINDAQT_IMPORT_DBUS REQUIRED IMPORTED_TARGET dbus-1)
add_library(qindaqt_keyring_legacy_reader STATIC import/legacy_wire.cpp import/legacy_wire_codec.cpp
    import/legacy_secret_service.cpp import/legacy_kwallet.cpp import/legacy_reader.cpp)
add_library(QindaQt::KeyringLegacyReader ALIAS qindaqt_keyring_legacy_reader)
target_link_libraries(qindaqt_keyring_legacy_reader PUBLIC QindaQt::KeyringStorage Qt6::Core PRIVATE PkgConfig::QINDAQT_IMPORT_DBUS OpenSSL::Crypto)
qindaqt_enable_warnings(qindaqt_keyring_legacy_reader)

qt_add_executable(qindaqt-keyring-import app/import_main.cpp import/import_passwords.cpp)
target_link_libraries(qindaqt-keyring-import PRIVATE QindaQt::KeyringImportStore QindaQt::KeyringImportPolicy
    QindaQt::KeyringLegacyReader qindaqt_keyring_service QindaQt::SessionLockState QindaQt::CompositorAttachment)
target_compile_definitions(qindaqt-keyring-import PRIVATE QINDAQT_KEYRING_PROMPT_PATH="${CMAKE_INSTALL_FULL_BINDIR}/qindaqt-keyring-prompt")
qindaqt_enable_warnings(qindaqt-keyring-import)
install(TARGETS qindaqt-keyring-import RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT QindaQtKeyring)

# Declared reasons and agent recognition (ADR-0467). Kept as one additive block.
target_sources(qindaqt_keyring_service PRIVATE daemon/reason_registry.h daemon/reason_registry.cpp
    daemon/agent_recognition.h daemon/agent_recognition.cpp daemon/prompt_context.h daemon/prompt_context.cpp
    daemon/reason_methods.cpp)

# Supported way to declare a reason for keyring requests. Talks to the daemon
# only through D-Bus; it links no daemon code.
qt_add_executable(qindaqt-keyringctl ctl/main.cpp ctl/options.cpp ctl/keyring_bus.cpp ctl/run_child.cpp)
target_link_libraries(qindaqt-keyringctl PRIVATE Qt6::Core Qt6::DBus)
qindaqt_enable_warnings(qindaqt-keyringctl)
install(TARGETS qindaqt-keyringctl RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT QindaQtKeyring)

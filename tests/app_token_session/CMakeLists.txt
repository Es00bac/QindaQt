# ADR-0460: ApplicationTokenSession focused rows (private objects only; the
# fake transport never touches a D-Bus bus).
qt_add_executable(tst_application_token_session tst_application_token_session.cpp)
target_compile_definitions(tst_application_token_session PRIVATE
    QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    QINDAQT_BUILD_QML_IMPORT_PATH="${CMAKE_BINARY_DIR}/qml")
target_link_libraries(tst_application_token_session PRIVATE
    QindaQt::AppTokenSession QindaQt::SettingsProtocol Qt6::Test Qt6::Qml)
add_dependencies(tst_application_token_session qindaqt_tokens_qmlplugin)
add_test(NAME qindaqt.app-token-session COMMAND tst_application_token_session)
set_tests_properties(qindaqt.app-token-session PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen" LABELS "apps;appearance" TIMEOUT 60)
qindaqt_enable_warnings(tst_application_token_session)

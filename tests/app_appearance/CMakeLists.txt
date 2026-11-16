qt_add_executable(tst_app_appearance_resolver tst_app_appearance_resolver.cpp)
target_compile_definitions(tst_app_appearance_resolver PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(tst_app_appearance_resolver PRIVATE QindaQt::AppAppearance Qt6::Test)
add_test(NAME qindaqt.app-appearance-resolver COMMAND tst_app_appearance_resolver)
qt_add_executable(tst_application_appearance_controller tst_application_appearance_controller.cpp)
target_compile_definitions(tst_application_appearance_controller PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(tst_application_appearance_controller PRIVATE QindaQt::AppAppearance QindaQt::SettingsProtocol Qt6::Test)
add_test(NAME qindaqt.app-appearance-controller COMMAND tst_application_appearance_controller)
set_tests_properties(qindaqt.app-appearance-controller PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
qt_add_executable(tst_density_preference tst_density_preference.cpp)
target_compile_definitions(tst_density_preference PRIVATE QINDAQT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(tst_density_preference PRIVATE QindaQt::AppAppearance QindaQt::TokensQml QindaQt::SettingsProtocol Qt6::Test)
add_test(NAME qindaqt.app-appearance-density COMMAND tst_density_preference)
set_tests_properties(qindaqt.app-appearance-density PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

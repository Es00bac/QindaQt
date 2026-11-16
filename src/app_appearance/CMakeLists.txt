add_library(qindaqt_app_appearance STATIC
    include/qindaqt/app_appearance/application_appearance_controller.h
    include/qindaqt/app_appearance/appearance_resolver.h
    include/qindaqt/app_appearance/density_preference.h
    src/application_appearance_controller.cpp
    src/application_appearance_density.cpp
    src/application_appearance_tokens.cpp
    src/appearance_resolver.cpp
    src/density_preference.cpp
)
add_library(QindaQt::AppAppearance ALIAS qindaqt_app_appearance)
target_include_directories(qindaqt_app_appearance PUBLIC include)
target_link_libraries(qindaqt_app_appearance
    PUBLIC Qt6::Core Qt6::Gui qindaqt_themes QindaQt::SettingsClient QindaQt::DesignTokens
    PRIVATE QindaQt::DesignTokens
)
target_compile_features(qindaqt_app_appearance PUBLIC cxx_std_20)
set_target_properties(qindaqt_app_appearance PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ADR-0460: the shared Tokens publisher for QindaTK-based applications. A
# separate library so qindaqt_app_appearance keeps its link surface (Settings
# and others do not need the QML engine or the Tokens plugin library).
add_library(qindaqt_app_token_session STATIC
    include/qindaqt/app_appearance/application_token_session.h
    src/application_token_session.cpp
)
add_library(QindaQt::AppTokenSession ALIAS qindaqt_app_token_session)
target_include_directories(qindaqt_app_token_session PUBLIC include)
target_link_libraries(qindaqt_app_token_session
    PUBLIC QindaQt::AppAppearance QindaQt::SettingsClient QindaQt::TokensQml
           Qt6::Core Qt6::DBus Qt6::Qml
)
target_compile_features(qindaqt_app_token_session PUBLIC cxx_std_20)
set_target_properties(qindaqt_app_token_session PROPERTIES POSITION_INDEPENDENT_CODE ON)

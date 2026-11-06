# SPDX-License-Identifier: LGPL-3.0-or-later
# Resident-service lifetime contract with its manager (ADR-0445): the
# keep-alive ping, and the failure status a service exits with when the bus it
# was constructed on is lost.
qt_add_library(qindaqt_service_watchdog STATIC)
add_library(QindaQt::ServiceWatchdog ALIAS qindaqt_service_watchdog)
target_sources(qindaqt_service_watchdog PRIVATE
    src/systemd_watchdog.cpp src/bus_loss_exit.cpp
    PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/qindaqt/platform/service_watchdog/systemd_watchdog.h
    include/qindaqt/platform/service_watchdog/bus_loss_exit.h)
target_link_libraries(qindaqt_service_watchdog PUBLIC Qt6::Core Qt6::DBus)
target_compile_features(qindaqt_service_watchdog PUBLIC cxx_std_20)
set_target_properties(qindaqt_service_watchdog PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_service_watchdog)
install(TARGETS qindaqt_service_watchdog EXPORT QindaQtTargets
    FILE_SET HEADERS DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

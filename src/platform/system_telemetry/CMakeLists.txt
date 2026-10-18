# SPDX-License-Identifier: LGPL-3.0-or-later
qt_add_library(qindaqt_system_telemetry STATIC)
add_library(QindaQt::SystemTelemetry ALIAS qindaqt_system_telemetry)
target_sources(qindaqt_system_telemetry PRIVATE
    src/linux_telemetry_p.h src/linux_telemetry_proc.cpp
    src/linux_telemetry_sensors.cpp src/linux_telemetry_reader.cpp src/system_telemetry.cpp
    PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/qindaqt/platform/system_telemetry/system_telemetry.h)
target_link_libraries(qindaqt_system_telemetry PUBLIC Qt6::Core)
target_compile_features(qindaqt_system_telemetry PUBLIC cxx_std_20)
qindaqt_enable_warnings(qindaqt_system_telemetry)
install(TARGETS qindaqt_system_telemetry EXPORT QindaQtTargets FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Concurrent DBus Gui Qml Quick)

add_subdirectory(core)
add_subdirectory(hardware)
add_subdirectory(charts)

# The view model is a library, not part of the executable, so tests can link
# it without dragging in a QML engine or a window.
qt_add_library(qindaqt_system_monitor_view STATIC
    ui/monitor_facade.cpp
    ui/monitor_facade.h
    ui/process_table_model.cpp
    ui/process_table_model.h
    app_shell/system_monitor_actions.cpp
    app_shell/system_monitor_actions.h
)
add_library(QindaQt::SystemMonitorView ALIAS qindaqt_system_monitor_view)
target_include_directories(qindaqt_system_monitor_view PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/ui" "${CMAKE_CURRENT_SOURCE_DIR}/app_shell")
target_link_libraries(qindaqt_system_monitor_view
    PUBLIC Qt6::Core Qt6::Gui QindaQt::AppShell
    PRIVATE QindaQt::SystemMonitorHardware Qt6::Concurrent
)
target_compile_features(qindaqt_system_monitor_view PUBLIC cxx_std_20)
set_target_properties(qindaqt_system_monitor_view
    PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON AUTOUIC OFF)
qindaqt_enable_warnings(qindaqt_system_monitor_view)

qt_add_executable(qindaqt-system-monitor main.cpp)

# AGENT-CONTRACT: charts/ (QindaQt::SystemMonitorCharts) owns history, display
# preferences and the chart items; the QML here only presents them.
#
# AGENT-CONTRACT: the interface is QML built on QindaTK (dev-libs/qindatk),
# which supplies the telemetry primitives -- Tk.Graph, Tk.Meter, Tk.Sparkline,
# Tk.DataTable -- and the QindaTK.QindaQt bridge that feeds the desktop's
# QST-1 tokens into the toolkit theme. Nothing links QindaTK: the module is on
# Qt's QML import path and this application uses none of its C++ API.
qt_add_qml_module(qindaqt-system-monitor
    URI QindaQt.SystemMonitor
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Dashboard.qml
        qml/StackedDashboard.qml
        qml/panels/CpuPanel.qml
        qml/panels/MemoryPanel.qml
        qml/panels/DisksPanel.qml
        qml/panels/NetworkPanel.qml
        qml/panels/ProcessPanel.qml
        qml/panels/HardwarePanel.qml
        qml/panels/SensorsPanel.qml
        qml/parts/MonitorPanel.qml
        qml/parts/Readout.qml
        qml/parts/MeterRow.qml
        qml/parts/Chart.qml
        qml/parts/ChartSettings.qml
        qml/parts/DisplayChoice.qml
        qml/parts/RingGauge.qml
        qml/parts/ValueDisplay.qml
        qml/parts/SensorCard.qml
        qml/parts/ProcessDetails.qml
        qml/parts/ProcessActions.qml
        qml/parts/MonitorMenuBar.qml
        qml/parts/CoreGrid.qml
        qml/parts/CpuSummary.qml
        qml/parts/GpuCard.qml
)

target_link_libraries(qindaqt-system-monitor
    PRIVATE
        QindaQt::SystemMonitorCore
        QindaQt::SystemMonitorHardware
        QindaQt::SystemMonitorCharts
        QindaQt::SystemMonitorView
        QindaQt::AppShell
        QindaQt::AppShellMenuExport
        QindaQt::AppTokenSession
        Qt6::Concurrent
        Qt6::DBus
        Qt6::Gui
        Qt6::Quick
)
target_compile_features(qindaqt-system-monitor PRIVATE cxx_std_20)
set_target_properties(qindaqt-system-monitor PROPERTIES CXX_EXTENSIONS OFF AUTOUIC OFF)
qindaqt_enable_warnings(qindaqt-system-monitor)

# AGENT-GUARD: AppShell's backing library is installed into Qt's QML tree,
# not the system library path, so a bare install gives an executable that
# cannot start at all: "libqindaqt_app_shell.so: cannot open shared object
# file". This is the same relative lookup the viewer and the other first-party
# applications use, and it survives relocation into a staged prefix.
set(system_monitor_bindir "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}")
set(system_monitor_qmldir "${QT6_INSTALL_QML}")
cmake_path(ABSOLUTE_PATH system_monitor_qmldir
    BASE_DIRECTORY "${CMAKE_INSTALL_PREFIX}" NORMALIZE)
cmake_path(RELATIVE_PATH system_monitor_qmldir
    BASE_DIRECTORY "${system_monitor_bindir}"
    OUTPUT_VARIABLE system_monitor_qml_relative)
set_target_properties(qindaqt-system-monitor PROPERTIES
    INSTALL_RPATH "$ORIGIN/${system_monitor_qml_relative}/QindaQt/AppShell;$ORIGIN/${system_monitor_qml_relative}/QindaQt/Tokens")

install(TARGETS qindaqt-system-monitor
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT SystemMonitor)
install(FILES org.qindaqt.SystemMonitor.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications" COMPONENT SystemMonitor)
install(FILES icons/org.qindaqt.SystemMonitor.svg
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps" COMPONENT SystemMonitor)

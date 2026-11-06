# SPDX-License-Identifier: GPL-3.0-or-later
qt_add_library(qindaqt_native_lock_runtime STATIC)
add_library(QindaQt::NativeLockRuntime ALIAS qindaqt_native_lock_runtime)
target_sources(qindaqt_native_lock_runtime PRIVATE
  src/native_lock_runtime.cpp
  PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
  include/qindaqt/session/native_lock_runtime/native_lock_runtime.h)
target_link_libraries(qindaqt_native_lock_runtime PUBLIC
  Qt6::Core QindaQt::IdleObservation QindaQt::LockPreferences
  QindaQt::NativeLockService QindaQt::SessionLockState QindaQt::PowerClient QindaQt::RecoveryBackoff)
target_compile_features(qindaqt_native_lock_runtime PUBLIC cxx_std_20)
set_target_properties(qindaqt_native_lock_runtime PROPERTIES CXX_EXTENSIONS OFF)
qindaqt_enable_warnings(qindaqt_native_lock_runtime)
# AGENT-GUARD: write this destination unescaped. A backslash before the dollar (valid only inside
# install(CODE) strings) reaches cmake_install.cmake as a literal ${CMAKE_INSTALL_INCLUDEDIR} that is
# evaluated at install time, where the variable is unset: the header then lands in <prefix>/qindaqt/...
# instead of include/, and a staged install with prefix / (session.installed-plugin-discovery) aborts with
# "file called with network path DESTINATION".
install(TARGETS qindaqt_native_lock_runtime EXPORT QindaQtTargets FILE_SET HEADERS
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

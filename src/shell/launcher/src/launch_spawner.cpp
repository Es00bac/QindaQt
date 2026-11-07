// SPDX-License-Identifier: LGPL-3.0-or-later
#include "launch_spawner.h"

#include <QProcess>

namespace QindaQt::Shell::Launcher {
namespace {

bool isForwardedVariable(const QString &name)
{
  // AGENT-CONTRACT: This allowlist is the launcher's child-environment
  // authority (documented in docs/wiki/shell/launcher.md). Session identity,
  // locale, configuration, authentication paths, and runtime discovery survive; everything else —
  // including QindaQt's own development overrides and any caller-injected
  // variables — is stripped before the child starts.
  static const QStringList exact {
    QStringLiteral("HOME"),
    QStringLiteral("PATH"),
    QStringLiteral("LANG"),
    QStringLiteral("LC_ALL"),
    QStringLiteral("XDG_RUNTIME_DIR"),
    QStringLiteral("XDG_CONFIG_HOME"),
    QStringLiteral("XDG_DATA_HOME"),
    QStringLiteral("XDG_CACHE_HOME"),
    QStringLiteral("XDG_STATE_HOME"),
    QStringLiteral("XAUTHORITY"),
    QStringLiteral("SSH_AUTH_SOCK"),
    QStringLiteral("XDG_DATA_DIRS"),
    QStringLiteral("XDG_CONFIG_DIRS"),
    QStringLiteral("XDG_SESSION_TYPE"),
    QStringLiteral("XDG_SESSION_ID"),
    QStringLiteral("XDG_SESSION_DESKTOP"),
    QStringLiteral("XDG_CURRENT_DESKTOP"),
    QStringLiteral("WAYLAND_DISPLAY"),
    QStringLiteral("DISPLAY"),
    QStringLiteral("DBUS_SESSION_BUS_ADDRESS"),
    QStringLiteral("QT_QPA_PLATFORM"),
    QStringLiteral("QT_SCALE_FACTOR"),
    // AGENT-GUARD: the toolkit appearance variables must reach launched apps.
    // sessionenvironment.cpp sets QT_QPA_PLATFORMTHEME=qindaqt and the Quick
    // Controls style for the whole session; stripping them here left every app
    // started from the dock or launcher unthemed while the same app started
    // from a terminal was themed (bug hunt 2026-11-07). The others are user
    // toolkit overrides that keep authority over the session defaults.
    QStringLiteral("QT_QPA_PLATFORMTHEME"),
    QStringLiteral("QT_QUICK_CONTROLS_STYLE"),
    QStringLiteral("QT_STYLE_OVERRIDE"),
    QStringLiteral("QT_SCREEN_SCALE_FACTORS"),
    QStringLiteral("QT_FONT_DPI"),
    QStringLiteral("GTK_THEME"),
    QStringLiteral("XCURSOR_THEME"),
    QStringLiteral("XCURSOR_SIZE"),
    // AGENT-GUARD: the input-method variables must reach every launched
    // application. A toolkit reads them once at startup to build its input
    // context, so an app that starts without them can never receive
    // input-method text -- no dictation, no on-screen keyboard commit, no
    // complex-script input -- and nothing reports the loss, because the
    // sender's commit succeeds against whatever context does hold focus.
    // sessionenvironment.cpp sets these for the session; stripping them here
    // made that setting inert for exactly the processes that needed it.
    QStringLiteral("QT_IM_MODULE"),
    QStringLiteral("GTK_IM_MODULE"),
    QStringLiteral("XMODIFIERS"),
  };
  return exact.contains(name) || name.startsWith(QLatin1String("LC_"));
}

} // namespace

QProcessEnvironment sanitizedChildEnvironment(const QProcessEnvironment &base)
{
  QProcessEnvironment sanitized;
  for (const QString &name : base.keys()) {
    if (isForwardedVariable(name))
      sanitized.insert(name, base.value(name));
  }
  return sanitized;
}

SpawnResult QProcessLaunchSpawner::spawn(const SpawnRequest &request)
{
  if (request.program.isEmpty()) {
    return { false, QStringLiteral("spawn request has no program") };
  }

  QProcess process;
  process.setProgram(request.program);
  process.setArguments(request.arguments);
  process.setProcessEnvironment(
      sanitizedChildEnvironment(QProcessEnvironment::systemEnvironment()));
  if (!request.workingDirectory.isEmpty())
    process.setWorkingDirectory(request.workingDirectory);

  // AGENT-GUARD: Only the instance startDetached overload honors the
  // per-process environment; the static overloads silently inherit the
  // unsanitized shell environment.
  qint64 pid = 0;
  if (!process.startDetached(&pid)) {
    return { false, QStringLiteral("could not start %1").arg(request.program) };
  }
  return { true, {} };
}

} // namespace QindaQt::Shell::Launcher

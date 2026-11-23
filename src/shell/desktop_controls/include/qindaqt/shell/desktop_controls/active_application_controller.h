// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

namespace QindaQt::ShellTaskListApplet {
class TaskListAppletController;
}

namespace QindaQt::Shell::GlobalMenu {
class GlobalMenuAppletAccess;
}

namespace QindaQt::Shell::DesktopControls {

struct ActiveApplicationGrants {
  bool windowsRead = false;
  bool windowsManage = false;

  friend bool operator==(const ActiveApplicationGrants &,
                         const ActiveApplicationGrants &) = default;
};

// The GNOME-style "active application" indicator: the focused task-list row's
// application name and icon, with a popup offering Minimize and Close. Truth
// and every intent come from the borrowed task-list facade, which applies its
// own grants, generation fence, and pending marker before any dispatch.
//
// While no window is focused and the global menu presents the shell's desktop
// menu (ADR-0260), the indicator names the application that menu belongs to
// (the File Manager, as Finder on macOS) from the global menu facade's
// read-only desktop-menu facts. A focused window always wins; there are no
// window actions to offer in that state.
//
// AGENT-CONTRACT: both borrowed facades may be null and must otherwise
// outlive this controller on the GUI thread. The global menu facade is read
// only (desktopMenuShown/Title/IconName) and only when windows.read is
// granted. This controller never sees compositor objects or window
// identifiers other than the task facade's opaque task id.
class ActiveApplicationController final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ available NOTIFY stateChanged)
  Q_PROPERTY(QString phaseText READ phaseText NOTIFY stateChanged)
  Q_PROPERTY(bool hasActiveWindow READ hasActiveWindow NOTIFY stateChanged)
  // True while no window is focused and the desktop menu stands for the
  // desktop; applicationName/iconName then name its application.
  Q_PROPERTY(bool desktopMenuShown READ desktopMenuShown NOTIFY stateChanged)
  Q_PROPERTY(QString title READ title NOTIFY stateChanged)
  Q_PROPERTY(QString applicationName READ applicationName NOTIFY stateChanged)
  Q_PROPERTY(QString applicationId READ applicationId NOTIFY stateChanged)
  Q_PROPERTY(QString iconName READ iconName NOTIFY stateChanged)
  Q_PROPERTY(bool iconResolved READ iconResolved NOTIFY stateChanged)
  Q_PROPERTY(QString iconText READ iconText NOTIFY stateChanged)
  Q_PROPERTY(int windowCount READ windowCount NOTIFY stateChanged)
  Q_PROPERTY(bool isContainer READ isContainer NOTIFY stateChanged)
  Q_PROPERTY(bool minimized READ minimized NOTIFY stateChanged)
  Q_PROPERTY(bool pending READ pending NOTIFY stateChanged)
  Q_PROPERTY(QString taskId READ taskId NOTIFY stateChanged)
  // The task-list generation the indicator would fence an intent with.
  Q_PROPERTY(quint64 revision READ revision NOTIFY stateChanged)
  // Advances exactly when the published row changes. A popup compares it to
  // the value it was opened with to know that what it displays has changed;
  // the generation cannot serve, because it advances for every publication
  // (a terminal spinner on any window) while the popup's content did not.
  Q_PROPERTY(quint64 rowRevision READ rowRevision NOTIFY stateChanged)
  Q_PROPERTY(bool canManage READ canManage NOTIFY stateChanged)
  Q_PROPERTY(QString accessibleName READ accessibleName NOTIFY stateChanged)
  Q_PROPERTY(QString accessibleDescription READ accessibleDescription NOTIFY stateChanged)
  Q_PROPERTY(bool feedbackPresent READ feedbackPresent NOTIFY feedbackChanged)
  Q_PROPERTY(QString feedback READ feedback NOTIFY feedbackChanged)

public:
  ActiveApplicationController(ShellTaskListApplet::TaskListAppletController *taskList,
                              ActiveApplicationGrants grants,
                              GlobalMenu::GlobalMenuAppletAccess *globalMenu = nullptr,
                              QObject *parent = nullptr);

  [[nodiscard]] bool available() const noexcept;
  [[nodiscard]] QString phaseText() const;
  [[nodiscard]] bool hasActiveWindow() const noexcept { return !m_row.isEmpty(); }
  [[nodiscard]] bool desktopMenuShown() const;
  [[nodiscard]] QString title() const;
  [[nodiscard]] QString applicationName() const;
  [[nodiscard]] QString applicationId() const;
  [[nodiscard]] QString iconName() const;
  [[nodiscard]] bool iconResolved() const;
  [[nodiscard]] QString iconText() const;
  [[nodiscard]] int windowCount() const;
  [[nodiscard]] bool isContainer() const;
  [[nodiscard]] bool minimized() const;
  [[nodiscard]] bool pending() const;
  [[nodiscard]] QString taskId() const;
  [[nodiscard]] quint64 revision() const;
  [[nodiscard]] quint64 rowRevision() const noexcept { return m_rowRevision; }
  [[nodiscard]] bool canManage() const;
  [[nodiscard]] QString accessibleName() const;
  [[nodiscard]] QString accessibleDescription() const;
  [[nodiscard]] bool feedbackPresent() const noexcept { return !m_feedback.isEmpty(); }
  [[nodiscard]] QString feedback() const { return m_feedback; }

  Q_INVOKABLE bool raise();
  Q_INVOKABLE bool minimize();
  Q_INVOKABLE bool ungroupContainer();
  Q_INVOKABLE bool close();
  Q_INVOKABLE void clearFeedback();

Q_SIGNALS:
  void stateChanged();
  void feedbackChanged();

private:
  void reproject();
  [[nodiscard]] bool dispatchAllowed(QString *message) const;
  void publishFeedback(const QString &message);

  ShellTaskListApplet::TaskListAppletController *m_taskList = nullptr;
  GlobalMenu::GlobalMenuAppletAccess *m_globalMenu = nullptr;
  ActiveApplicationGrants m_grants;
  QVariantMap m_row;
  // What the last stateChanged published besides the row, so a reprojection
  // that changes none of the three is silent.
  bool m_published = false;
  quint64 m_rowRevision = 0;
  QString m_publishedPhase;
  bool m_publishedManageable = false;
  QString m_feedback;
};

} // namespace QindaQt::Shell::DesktopControls

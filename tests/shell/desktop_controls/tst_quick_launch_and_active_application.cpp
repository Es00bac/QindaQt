// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_controls_test_support.h"

#include "qindaqt/shell/desktop_controls/active_application_controller.h"
#include "qindaqt/shell/desktop_controls/quick_launch_controller.h"

#include <qindaqt/shell/global_menu/applet/globalmenuappletaccess.h>
#include <qindaqt/shell/icons/desktop_entry_icon_resolver.h>

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using namespace QindaQt::Shell::DesktopControls;
using namespace QindaQt::Tests::DesktopControls;
using QindaQt::ShellTaskListApplet::TaskListAppletController;

class QuickLaunchAndActiveApplicationTests final : public QObject {
  Q_OBJECT

private Q_SLOTS:
  void quickLaunchMirrorsPinnedEntriesIndependentlyOfTheLauncherQuery();
  void quickLaunchRefusesUnknownOrUngrantedActivation();
  void activeApplicationFollowsTheActiveTaskRow();
  void activeApplicationRaisesAndUngroupsContainers();
  void activeApplicationIntentsAreFencedByGrantsAndPending();
  void activeApplicationAndTaskRowsShowDesktopEntryNames();
  void activeApplicationNamesTheDesktopMenuWhileNoWindowIsFocused();
  void activeApplicationIgnoresPublicationsThatChangeNothingItShows();
  void quickLaunchIgnoresPublicationsThatChangeNoRunningWindow();
};

namespace {

// A minimal desktop-channel tree (ADR-0260): one application menu.
QindaQt::Shell::GlobalMenu::Protocol::MenuTree desktopMenuTree()
{
  using namespace QindaQt::Shell::GlobalMenu::Protocol;
  MenuItem lock;
  lock.id = QStringLiteral("desktop.lock-screen");
  lock.text = QStringLiteral("Lock Screen");
  MenuItem application;
  application.id = QStringLiteral("desktop.menu.application");
  application.kind = MenuItemKind::Submenu;
  application.text = QStringLiteral("File Manager");
  application.children = {lock};
  MenuTree tree;
  tree.revision = 1;
  tree.items = {application};
  return tree;
}

QVariantMap rowForTask(const TaskListAppletController &taskList, const QString &taskId)
{
  for (const QVariant &value : taskList.entryRows()) {
    const QVariantMap row = value.toMap();
    if (row.value(QStringLiteral("taskId")).toString() == taskId) {
      return row;
    }
  }
  return {};
}

} // namespace

void QuickLaunchAndActiveApplicationTests::activeApplicationAndTaskRowsShowDesktopEntryNames()
{
  // The composition's resolver maps raw compositor ids to desktop-entry
  // names; the task rows carry the result, so the active application
  // indicator, its accessible name, and the task buttons agree.
  QTemporaryDir applications;
  QVERIFY(applications.isValid());
  QFile editorEntry(applications.filePath(QStringLiteral("org.qindaqt.TextEditor.desktop")));
  QVERIFY(editorEntry.open(QIODevice::WriteOnly));
  QVERIFY(editorEntry.write("[Desktop Entry]\nType=Application\nName=Text Editor\n"
                            "Icon=accessories-text-editor\n") > 0);
  editorEntry.close();
  const QindaQt::Shell::Icons::DesktopEntryIconResolver resolver({applications.path()});

  TaskListStack tasks;
  TaskListAppletController taskList(
      tasks.source, tasks.authority, tasks.port, {true, true, true}, {}, {},
      [&resolver](const QString &applicationId, const QString &reportedName) {
        return resolver.applicationDisplayName(applicationId, reportedName);
      });
  ActiveApplicationController active(&taskList, {true, true});
  auto facts = TaskListStack::activeEditorFacts();
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(active.applicationId(), QStringLiteral("org.qindaqt.TextEditor"));
  QCOMPARE(active.applicationName(), QStringLiteral("Text Editor"));
  QCOMPARE(active.accessibleName(), QStringLiteral("Active application: Text Editor"));
  const QVariantMap editorRow = rowForTask(taskList, QStringLiteral("w-editor"));
  QCOMPARE(editorRow.value(QStringLiteral("applicationName")).toString(),
           QStringLiteral("Text Editor"));
  QVERIFY(editorRow.value(QStringLiteral("accessibleName")).toString()
              .startsWith(QStringLiteral("Text Editor")));

  // No desktop entry and a Wayland window reporting its raw app id: the
  // prettified id, never "org.qindaqt.Terminal".
  facts[0].active = false;
  facts[1].active = true;
  facts[1].minimized = false;
  facts[1].applicationName = facts[1].applicationId;
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(active.taskId(), QStringLiteral("w-terminal"));
  QCOMPARE(active.applicationName(), QStringLiteral("Terminal"));
  QCOMPARE(active.accessibleName(), QStringLiteral("Active application: Terminal"));
  const QVariantMap terminalRow = rowForTask(taskList, QStringLiteral("w-terminal"));
  QCOMPARE(terminalRow.value(QStringLiteral("applicationName")).toString(),
           QStringLiteral("Terminal"));
  QVERIFY(!terminalRow.value(QStringLiteral("accessibleName")).toString()
               .contains(QStringLiteral("org.qindaqt")));
}

void QuickLaunchAndActiveApplicationTests::
    quickLaunchMirrorsPinnedEntriesIndependentlyOfTheLauncherQuery()
{
  LauncherStack stack;
  QVERIFY(stack.root.isValid());
  QVERIFY(stack.addEntry(QStringLiteral("editor.desktop"), QStringLiteral("Fixture Editor"),
                         QStringLiteral("/bin/true"), QStringLiteral("Icon=accessories-text-editor\n")));
  QVERIFY(stack.addEntry(QStringLiteral("terminal.desktop"), QStringLiteral("Fixture Terminal"),
                         QStringLiteral("/bin/true")));
  QVERIFY(stack.scanner.start());
  stack.publishPinned({QStringLiteral("terminal"), QStringLiteral("editor")});
  QindaQt::Shell::Launcher::LauncherAppletController launcher(
      &stack.scanner, &stack.persistence, &stack.executor, true);

  QuickLaunchController quickLaunch(&launcher, true);
  QVERIFY(quickLaunch.available());
  QCOMPARE(quickLaunch.phaseText(), QStringLiteral("ready"));
  QCOMPARE(quickLaunch.count(), 2);
  const QVariantMap first = quickLaunch.rows().constFirst().toMap();
  QCOMPARE(first.value(QStringLiteral("entryId")).toString(), QStringLiteral("terminal"));
  QCOMPARE(first.value(QStringLiteral("index")).toInt(), 0);
  const QVariantMap second = quickLaunch.rows().constLast().toMap();
  QCOMPARE(second.value(QStringLiteral("displayText")).toString(), QStringLiteral("Fixture Editor"));
  QCOMPARE(second.value(QStringLiteral("iconName")).toString(),
           QStringLiteral("accessories-text-editor"));
  QCOMPARE(second.value(QStringLiteral("accessibleName")).toString(),
           QStringLiteral("Fixture Editor"));

  // AGENT-NOTE (regression): typing in the launcher popup collapses the
  // launcher's own sections to search results; the pinned strip must not
  // follow that query.
  launcher.setQuery(QStringLiteral("zzz-no-match"));
  QCOMPARE(quickLaunch.count(), 2);

  QVERIFY(quickLaunch.activate(QStringLiteral("editor")));
  QCOMPARE(stack.spawner.requests.size(), 1);
  QVERIFY(!quickLaunch.feedbackPresent());
}

void QuickLaunchAndActiveApplicationTests::quickLaunchRefusesUnknownOrUngrantedActivation()
{
  LauncherStack stack;
  QVERIFY(stack.addEntry(QStringLiteral("editor.desktop"), QStringLiteral("Fixture Editor"),
                         QStringLiteral("/bin/true")));
  QVERIFY(stack.scanner.start());
  stack.publishPinned({QStringLiteral("editor")});
  QindaQt::Shell::Launcher::LauncherAppletController launcher(
      &stack.scanner, &stack.persistence, &stack.executor, true);

  QuickLaunchController granted(&launcher, true);
  QVERIFY(!granted.activate(QStringLiteral("terminal"))); // not pinned
  QVERIFY(granted.feedback().contains(QStringLiteral("no longer pinned")));
  QVERIFY(stack.spawner.requests.isEmpty());
  QVERIFY(!granted.unpin(QStringLiteral("terminal")));
  QVERIFY(!granted.moveUp(QStringLiteral("terminal")));
  granted.clearFeedback();
  QVERIFY(!granted.feedbackPresent());

  QuickLaunchController ungranted(&launcher, false);
  QVERIFY(!ungranted.available());
  QCOMPARE(ungranted.count(), 1); // rows stay visible, activation refuses
  QVERIFY(!ungranted.activate(QStringLiteral("editor")));
  QVERIFY(ungranted.feedback().contains(QStringLiteral("not granted")));
  QVERIFY(stack.spawner.requests.isEmpty());

  QuickLaunchController detached(nullptr, true);
  QCOMPARE(detached.phaseText(), QStringLiteral("unavailable"));
  QCOMPARE(detached.count(), 0);
  QVERIFY(!detached.activate(QStringLiteral("editor")));
}

void QuickLaunchAndActiveApplicationTests::activeApplicationFollowsTheActiveTaskRow()
{
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  ActiveApplicationController active(&taskList, {true, true});
  QSignalSpy stateSpy(&active, &ActiveApplicationController::stateChanged);
  QVERIFY(active.available());
  QVERIFY(!active.hasActiveWindow());
  QCOMPARE(active.accessibleName(), QStringLiteral("No active application"));
  QVERIFY(!active.canManage());

  const quint64 revision = tasks.publish(TaskListStack::activeEditorFacts());
  QVERIFY(revision > 0);
  QVERIFY(active.hasActiveWindow());
  QCOMPARE(active.taskId(), QStringLiteral("w-editor"));
  QCOMPARE(active.applicationId(), QStringLiteral("org.qindaqt.TextEditor"));
  QCOMPARE(active.applicationName(), QStringLiteral("App org.qindaqt.TextEditor"));
  QCOMPARE(active.title(), QStringLiteral("Title w-editor"));
  QCOMPARE(active.revision(), revision);
  QCOMPARE(active.windowCount(), 1);
  QVERIFY(!active.minimized());
  QVERIFY(active.canManage());
  QVERIFY(active.accessibleName().contains(QStringLiteral("App org.qindaqt.TextEditor")));
  QVERIFY(stateSpy.size() >= 1);

  // Focus moves: the indicator follows the new active row.
  auto facts = TaskListStack::activeEditorFacts();
  facts[0].active = false;
  facts[1].active = true;
  facts[1].minimized = false;
  tasks.publish(facts);
  QCOMPARE(active.taskId(), QStringLiteral("w-terminal"));

  // No active row at all: truthful absence.
  facts[1].active = false;
  tasks.publish(facts);
  QVERIFY(!active.hasActiveWindow());
  QCOMPARE(active.accessibleDescription(), QStringLiteral("No window is focused"));
}

void QuickLaunchAndActiveApplicationTests::
    activeApplicationNamesTheDesktopMenuWhileNoWindowIsFocused()
{
  // ADR-0260: with no focused window and the desktop menu presented, the
  // indicator reads like macOS's Finder name; a focused window always wins.
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  QindaQt::Shell::GlobalMenu::GlobalMenuAppletAccess globalMenu;
  ActiveApplicationController active(&taskList, {true, true}, &globalMenu);
  QSignalSpy stateSpy(&active, &ActiveApplicationController::stateChanged);
  QVERIFY(!active.desktopMenuShown());
  QCOMPARE(active.accessibleName(), QStringLiteral("No active application"));

  globalMenu.publishDesktopTree(desktopMenuTree(), QStringLiteral("File Manager"),
                                QStringLiteral("org.qindaqt.FileManager"));
  QVERIFY(stateSpy.size() >= 1);
  QVERIFY(active.desktopMenuShown());
  QVERIFY(!active.hasActiveWindow());
  QCOMPARE(active.applicationName(), QStringLiteral("File Manager"));
  QCOMPARE(active.iconName(), QStringLiteral("org.qindaqt.FileManager"));
  QCOMPARE(active.accessibleName(), QStringLiteral("Active application: File Manager"));
  QVERIFY(active.accessibleDescription().contains(QStringLiteral("File Manager menu")));
  // There is no window to act on.
  QVERIFY(!active.canManage());
  QVERIFY(!active.minimize());
  QVERIFY(!active.close());
  QCOMPARE(tasks.port.calls.size(), 0);

  // A focused window always wins over the desktop menu.
  tasks.publish(TaskListStack::activeEditorFacts());
  QVERIFY(!active.desktopMenuShown());
  QCOMPARE(active.applicationName(), QStringLiteral("App org.qindaqt.TextEditor"));

  auto facts = TaskListStack::activeEditorFacts();
  facts[0].active = false;
  tasks.publish(facts);
  QVERIFY(active.desktopMenuShown());
  // An application's menu presented in the bar takes the name away again.
  QindaQt::Shell::GlobalMenu::Protocol::MenuTree application = menuTree();
  globalMenu.publishTree(application);
  QVERIFY(!active.desktopMenuShown());
  QCOMPARE(active.accessibleName(), QStringLiteral("No active application"));

  // Without windows.read the facade is never read.
  globalMenu.publishUnavailable();
  QVERIFY(globalMenu.desktopMenuShown());
  ActiveApplicationController blind(&taskList, {false, true}, &globalMenu);
  QVERIFY(!blind.desktopMenuShown());
  QVERIFY(blind.applicationName().isEmpty());
}

void QuickLaunchAndActiveApplicationTests::activeApplicationIntentsAreFencedByGrantsAndPending()
{
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  ActiveApplicationController active(&taskList, {true, true});
  tasks.publish(TaskListStack::activeEditorFacts());

  QVERIFY(active.minimize());
  QCOMPARE(tasks.port.calls.size(), 1);
  QCOMPARE(tasks.port.lastCall().method, QStringLiteral("executeTaskIntent"));
  QCOMPARE(tasks.port.lastCall().firstId, QStringLiteral("w-editor"));
  QVERIFY(active.pending());
  QVERIFY(!active.canManage());
  QVERIFY(!active.close()); // pending fence
  QCOMPARE(tasks.port.calls.size(), 1);
  QVERIFY(active.feedback().contains(QStringLiteral("pending")));
  tasks.port.complete(tasks.port.lastCall(),
                      QindaQt::ShellTaskList::Operations::TaskListOperationStatus::Committed,
                      QStringLiteral("ok"), {});
  QTRY_VERIFY(!active.pending());

  QVERIFY(active.close());
  QCOMPARE(tasks.port.calls.size(), 2);
  tasks.port.complete(tasks.port.lastCall(),
                      QindaQt::ShellTaskList::Operations::TaskListOperationStatus::Rejected,
                      QStringLiteral("refused"), QStringLiteral("compositor refused"));
  QTRY_VERIFY(active.feedbackPresent());
  active.clearFeedback();

  ActiveApplicationController readOnly(&taskList, {true, false});
  QVERIFY(readOnly.hasActiveWindow());
  QVERIFY(!readOnly.canManage());
  QVERIFY(!readOnly.minimize());
  QVERIFY(readOnly.feedback().contains(QStringLiteral("not granted")));
  QCOMPARE(tasks.port.calls.size(), 2);

  ActiveApplicationController blind(&taskList, {false, true});
  QVERIFY(!blind.available());
  QVERIFY(!blind.hasActiveWindow());
  QCOMPARE(blind.phaseText(), QStringLiteral("unavailable"));
  QVERIFY(!blind.close());
  QCOMPARE(tasks.port.calls.size(), 2);
}

void QuickLaunchAndActiveApplicationTests::
    activeApplicationIgnoresPublicationsThatChangeNothingItShows()
{
  // AGENT-CONTRACT (ADR-0391): a terminal spinner republishes the task list
  // ten times a second. The indicator shows the ACTIVE window only, so a
  // spinner on any other window must not notify it.
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  ActiveApplicationController active(&taskList, {true, true});
  auto facts = TaskListStack::activeEditorFacts();
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(active.taskId(), QStringLiteral("w-editor"));
  QSignalSpy stateSpy(&active, &ActiveApplicationController::stateChanged);

  for (int generation = 0; generation < 50; ++generation) {
    facts[1].title = QStringLiteral("spinner %1").arg(generation);
    QVERIFY(tasks.publish(facts) > 0);
  }
  QCOMPARE(stateSpy.size(), 0);
  // The generation it would fence an intent with is nevertheless current: the
  // revision is the facade's, not a copy kept in a row that did not change.
  QCOMPARE(active.revision(), tasks.source.revision());
  QCOMPARE(active.revision(), taskList.generationRevision());

  // A change to what it does show notifies exactly once.
  facts[0].title = QStringLiteral("Editing a file");
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(stateSpy.size(), 1);
  QCOMPARE(active.title(), QStringLiteral("Editing a file"));
  QCOMPARE(active.revision(), tasks.source.revision());

  // The facade's phase is part of what it shows even when the row is equal:
  // a degraded source keeps the retained row but refuses intents.
  QVERIFY(active.canManage());
  tasks.source.markDegraded();
  tasks.authority.setUnavailable();
  QCOMPARE(active.phaseText(), QStringLiteral("degraded"));
  QVERIFY(!active.canManage());
  QCOMPARE(stateSpy.size(), 2);

  // Minimize dispatches with the current generation.
  QVERIFY(tasks.publish(facts) > 0);
  QVERIFY(active.minimize());
  QCOMPARE(tasks.port.lastCall().revision, tasks.source.revision());
}

void QuickLaunchAndActiveApplicationTests::
    quickLaunchIgnoresPublicationsThatChangeNoRunningWindow()
{
  LauncherStack stack;
  QVERIFY(stack.addEntry(QStringLiteral("editor.desktop"), QStringLiteral("Fixture Editor"),
                         QStringLiteral("/bin/true")));
  QVERIFY(stack.addEntry(QStringLiteral("terminal.desktop"), QStringLiteral("Fixture Terminal"),
                         QStringLiteral("/bin/true")));
  QVERIFY(stack.scanner.start());
  stack.publishPinned({QStringLiteral("editor"), QStringLiteral("terminal")});
  QindaQt::Shell::Launcher::LauncherAppletController launcher(
      &stack.scanner, &stack.persistence, &stack.executor, true);
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  QuickLaunchController quick(&launcher, true);
  quick.setWindowSource(
      &taskList,
      [](const QString &applicationId) {
        return applicationId == QStringLiteral("org.qindaqt.TextEditor")
            ? QStringLiteral("editor") : QString{};
      },
      {true, true});
  auto facts = TaskListStack::activeEditorFacts();
  QVERIFY(tasks.publish(facts) > 0);
  QSignalSpy stateSpy(&quick, &QuickLaunchController::stateChanged);
  const int rebuilt = quick.rebuildCount();

  // 100 publications that only retitle windows, as a spinner does: no row can
  // change, so none is built.
  for (int generation = 0; generation < 100; ++generation) {
    facts[0].title = QStringLiteral("spinner %1").arg(generation);
    facts[1].title = QStringLiteral("other %1").arg(generation);
    QVERIFY(tasks.publish(facts) > 0);
  }
  QCOMPARE(quick.rebuildCount(), rebuilt);
  QCOMPARE(stateSpy.size(), 0);

  // The skipped publications did not strand activation: it fences with the
  // generation the task list shows now, so the running editor comes forward
  // instead of being refused as stale or started a second time.
  QVERIFY(quick.activate(QStringLiteral("editor")));
  QCOMPARE(tasks.port.calls.size(), 1);
  QCOMPARE(tasks.port.lastCall().firstId, QStringLiteral("w-editor"));
  QCOMPARE(tasks.port.lastCall().revision, tasks.source.revision());
  QVERIFY(stack.spawner.requests.isEmpty());
  tasks.port.complete(tasks.port.lastCall(),
                      QindaQt::ShellTaskList::Operations::TaskListOperationStatus::Committed,
                      QStringLiteral("ok"), {});

  // A change to which window is active IS an input and rebuilds once.
  facts[0].active = false;
  facts[1].active = true;
  facts[1].minimized = false;
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(quick.rebuildCount(), rebuilt + 1);
  // So is a window that appears for a pinned application.
  facts.append(TaskListTest::standalone(QStringLiteral("w-editor-2"),
                                        QStringLiteral("org.qindaqt.TextEditor")));
  QVERIFY(tasks.publish(facts) > 0);
  QCOMPARE(quick.rebuildCount(), rebuilt + 2);
  QVERIFY(quick.claimedTaskIds().contains(QStringLiteral("w-editor-2")));
}


void QuickLaunchAndActiveApplicationTests::activeApplicationRaisesAndUngroupsContainers()
{
  TaskListStack tasks;
  TaskListAppletController taskList(tasks.source, tasks.authority, tasks.port,
                                    {true, true, true});
  ActiveApplicationController active(&taskList, {true, true});

  auto primary = TaskListTest::primary(QStringLiteral("w-1"),
                                       QStringLiteral("org.qindaqt.TextEditor"),
                                       QStringLiteral("c-studio"));
  primary.active = true;
  auto sibling = TaskListTest::standalone(QStringLiteral("w-2"),
                                          QStringLiteral("org.qindaqt.Terminal"));
  sibling.role = QindaQt::ShellTaskList::TaskWindowRole::ContainerMember;
  sibling.containerId = QStringLiteral("c-studio");
  const quint64 rev = tasks.publish({primary, sibling});
  QVERIFY(rev > 0);
  QVERIFY(active.hasActiveWindow());
  QVERIFY(active.isContainer());
  QVERIFY(active.raise());
  QCOMPARE(tasks.port.calls.size(), 1);
  QCOMPARE(tasks.port.lastCall().revision, rev);
  tasks.port.complete(tasks.port.lastCall(),
                      QindaQt::ShellTaskList::Operations::TaskListOperationStatus::Committed,
                      QStringLiteral("ok"), {});

  QVERIFY(active.ungroupContainer());
  QCOMPARE(tasks.port.calls.size(), 2);
  QCOMPARE(tasks.port.lastCall().revision, rev);
}

QTEST_GUILESS_MAIN(QuickLaunchAndActiveApplicationTests)
#include "tst_quick_launch_and_active_application.moc"

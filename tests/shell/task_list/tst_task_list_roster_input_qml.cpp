// SPDX-License-Identifier: GPL-3.0-or-later
// Roster input: clicks, intents with the displayed revision, keyboard and
// focus (ADR-0455); see task_list_roster_test_fixture.h.
#include "task_list_roster_test_fixture.h"

#include <QImage>
#include <QPainter>
#include <QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_TaskListPlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace RosterTest;


class TaskListRosterInputQmlTests final : public QObject {
  Q_OBJECT

private slots:
  void windowAndMemberAndContainerClicksUseRevision();
  void keyboardActivatesAndArrowsMoveFocus();
  void memberDelegatesSurviveRemovalAndTeardownWithoutErrors();
};

void TaskListRosterInputQmlTests::windowAndMemberAndContainerClicksUseRevision() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *b = nullptr;
  QTRY_VERIFY((b = plateFor(rig.roster, QStringLiteral("b"))) != nullptr);
  QTest::mouseClick(rig.window.get(), Qt::LeftButton, {},
                    centerIn(b, rig.window->contentItem()).toPoint());
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTask:b,7")});
  rig.clearCalls();

  QQuickItem *g3 = plateFor(rig.roster, QStringLiteral("g3"));
  const auto members = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  QTest::mouseClick(rig.window.get(), Qt::LeftButton, {},
                    centerIn(members.at(1), rig.window->contentItem()).toPoint());
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTaskWindow:g3,g3-m2,7")});
  rig.clearCalls();

  // Inside the plate but outside every icon (the bottom padding).
  const QPointF edge = g3->mapToItem(rig.window->contentItem(),
                                     QPointF(g3->width() - 3, g3->height() - 3));
  QTest::mouseClick(rig.window.get(), Qt::LeftButton, {}, edge.toPoint());
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTask:g3,7")});
  rig.clearCalls();

  // A pending entry is not clickable.
  QVariantList rows = e.rows;
  QVariantMap pending = rows.at(1).toMap();
  pending.insert(QStringLiteral("pending"), true);
  rows[1] = pending;
  rig.facade->setProperty("entryRows", rows);
  QTRY_VERIFY(!b->isEnabled());
  QTest::mouseClick(rig.window.get(), Qt::LeftButton, {},
                    centerIn(b, rig.window->contentItem()).toPoint());
  QVERIFY(rig.calls().isEmpty());
}

void TaskListRosterInputQmlTests::keyboardActivatesAndArrowsMoveFocus() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *a = nullptr;
  QTRY_VERIFY((a = plateFor(rig.roster, QStringLiteral("a"))) != nullptr);
  QQuickItem *b = plateFor(rig.roster, QStringLiteral("b"));
  a->forceActiveFocus(Qt::TabFocusReason);
  QVERIFY(a->hasActiveFocus());
  QTest::keyClick(rig.window.get(), Qt::Key_Down);
  QTRY_VERIFY(b->hasActiveFocus());
  QTest::keyClick(rig.window.get(), Qt::Key_Return);
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTask:b,7")});
  rig.clearCalls();
  QTest::keyClick(rig.window.get(), Qt::Key_Space);
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTask:b,7")});
  rig.clearCalls();

  QQuickItem *g3 = plateFor(rig.roster, QStringLiteral("g3"));
  const auto members = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  members.at(0)->forceActiveFocus(Qt::TabFocusReason);
  QTest::keyClick(rig.window.get(), Qt::Key_Down);
  QTRY_VERIFY(members.at(1)->hasActiveFocus());
  QTest::keyClick(rig.window.get(), Qt::Key_Return);
  QTRY_COMPARE(rig.calls(), QStringList{QStringLiteral("activateTaskWindow:g3,g3-m2,7")});
  QCOMPARE(members.at(1)->property("titleText").toString(), QStringLiteral("Member 2"));
}

// AGENT-GUARD: a member delegate's `host` is null while its Repeater creates
// or tears it down; the r56 shell logged `Cannot read property 'enabled' /
// 'vertical' / 'lifted' / 'rolledUp' of null` from this path. The registered
// task-list test rows run with QT_FATAL_WARNINGS=1, so any QML TypeError in
// the removal or destruction below aborts the row.
void TaskListRosterInputQmlTests::memberDelegatesSurviveRemovalAndTeardownWithoutErrors() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QTRY_VERIFY(plateFor(rig.roster, QStringLiteral("g9")) != nullptr);
  // Drop every container (and so every member delegate), then bring them back.
  QVariantList flat;
  flat << e.rows.at(0);
  rig.facade->setProperty("entryRows", flat);
  QTRY_VERIFY(plateFor(rig.roster, QStringLiteral("g9")) == nullptr);
  rig.facade->setProperty("entryRows", e.rows);
  QTRY_VERIFY(plateFor(rig.roster, QStringLiteral("g9")) != nullptr);
  // Null the host of a live member the way delegate creation/teardown does;
  // the bindings re-evaluate and must not raise TypeErrors. A message handler
  // (not QT_FATAL_WARNINGS, which does not reliably abort on QML binding
  // errors) counts them.
  QQuickItem *g3 = plateFor(rig.roster, QStringLiteral("g3"));
  QVERIFY(g3 != nullptr);
  const auto members = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  QVERIFY(!members.isEmpty());
  static int qmlErrors = 0;
  qmlErrors = 0;
  const auto previous = qInstallMessageHandler(
      [](QtMsgType, const QMessageLogContext &, const QString &message) {
        if (message.contains(QLatin1String("TypeError"))
            || message.contains(QLatin1String("ReferenceError")))
          ++qmlErrors;
      });
  for (QQuickItem *member : members)
    member->setProperty("host", QVariant::fromValue<QObject *>(nullptr));
  QTest::qWait(20);
  // Tear the whole roster down with live member delegates.
  rig.rosterOwner.reset();
  rig.roster = nullptr;
  QTest::qWait(20);
  qInstallMessageHandler(previous);
  QCOMPARE(qmlErrors, 0);
}

QTEST_MAIN(TaskListRosterInputQmlTests)
#include "tst_task_list_roster_input_qml.moc"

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

QTEST_MAIN(TaskListRosterInputQmlTests)
#include "tst_task_list_roster_input_qml.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
// Roster geometry, states and review pictures (ADR-0455); see
// task_list_roster_test_fixture.h. Pictures are written only when
// QINDAQT_REVIEW_DIR is set; run once per QT_SCALE_FACTOR for 1x and 2x.
#include "task_list_roster_test_fixture.h"

#include <QImage>
#include <QPainter>
#include <QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_TaskListPlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace RosterTest;


class TaskListRosterQmlTests final : public QObject {
  Q_OBJECT

private slots:
  void onePlatePerEntryWithMembersInOrder();
  void containerGeometryFollowsMemberCount();
  void manyMembersShowElevenAndANumeral();
  void activeEntryHasStripeFillAndInset();
  void containerAlwaysShowsItsStripe();
  void stateTreatments();
  void horizontalBarIsOneRow();
  void overflowingColumnScrolls();
  void reviewPictures();
};

void TaskListRosterQmlTests::onePlatePerEntryWithMembersInOrder() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QTRY_COMPARE(itemsNamed(rig.roster, QStringLiteral("taskListRosterPlate")).size(),
               e.rows.size());
  QQuickItem *g3 = plateFor(rig.roster, QStringLiteral("g3"));
  QVERIFY(g3 != nullptr);
  const auto members = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  QCOMPARE(members.size(), 3);
  for (int i = 0; i < 3; ++i) {
    QCOMPARE(members.at(i)->property("windowId").toString(),
             QStringLiteral("g3-m%1").arg(i + 1));
    if (i > 0)
      QVERIFY(members.at(i)->y() > members.at(i - 1)->y());
  }
  // Windows hold no member cells; plates are 40 wide and 4 apart.
  QQuickItem *a = plateFor(rig.roster, QStringLiteral("a"));
  QQuickItem *b = plateFor(rig.roster, QStringLiteral("b"));
  QVERIFY(a != nullptr && b != nullptr);
  QVERIFY(itemsNamed(a, QStringLiteral("taskListRosterMember")).isEmpty());
  QCOMPARE(a->width(), 40.0);
  QCOMPARE(a->height(), 40.0);
  QCOMPARE(b->y() - a->y(), 44.0);
  QCOMPARE(a->x(), 4.0);
}

void TaskListRosterQmlTests::containerGeometryFollowsMemberCount() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *g3 = nullptr;
  QTRY_VERIFY((g3 = plateFor(rig.roster, QStringLiteral("g3"))) != nullptr);
  // 3 members: one column of 22 px icons, 4 px apart, 7 px padding.
  QCOMPARE(g3->height(), 7.0 + 3 * 22 + 2 * 4 + 7);
  const auto m3 = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  QCOMPARE(m3.first()->width(), 22.0);
  QCOMPARE(m3.at(1)->y() - m3.at(0)->y(), 26.0);
  // 6 members: one column of 18 px icons, 3 px apart.
  QQuickItem *g6 = plateFor(rig.roster, QStringLiteral("g6"));
  QVERIFY(g6 != nullptr);
  QCOMPARE(g6->height(), 7.0 + 6 * 18 + 5 * 3 + 7);
  const auto m6 = itemsNamed(g6, QStringLiteral("taskListRosterMember"));
  QCOMPARE(m6.size(), 6);
  QCOMPARE(m6.first()->width(), 18.0);
  QCOMPARE(m6.at(1)->y() - m6.at(0)->y(), 21.0);
  QCOMPARE(m6.at(1)->x(), m6.at(0)->x());
  // 9 members: two columns of 12 px icons, 4 px gaps both ways.
  QQuickItem *g9 = plateFor(rig.roster, QStringLiteral("g9"));
  QVERIFY(g9 != nullptr);
  QCOMPARE(g9->height(), 7.0 + 5 * 12 + 4 * 4 + 7);
  const auto m9 = itemsNamed(g9, QStringLiteral("taskListRosterMember"));
  QCOMPARE(m9.size(), 9);
  QCOMPARE(m9.first()->width(), 12.0);
  QCOMPARE(m9.at(1)->x() - m9.at(0)->x(), 16.0);
  QCOMPARE(m9.at(2)->y() - m9.at(0)->y(), 16.0);
  // No icon of any container touches the stripe (0..3), the inset line (at
  // 37) or the plate edge: at least 3 px clear of each.
  for (QQuickItem *plate : {g3, g6, g9}) {
    for (QQuickItem *member : itemsNamed(plate, QStringLiteral("taskListRosterMember"))) {
      QVERIFY2(member->x() >= 6.0, "icon too close to the stripe");
      QVERIFY2(member->x() + member->width() <= 34.0, "icon too close to the inset line");
      QVERIFY(member->y() >= 7.0);
      QVERIFY(member->y() + member->height() <= plate->height() - 7.0);
    }
  }
}

void TaskListRosterQmlTests::manyMembersShowElevenAndANumeral() {
  Entries e;
  const Container big = container(QStringLiteral("big"), 20, QStringLiteral("#63C7BA"), false);
  e.rows << big.entry;
  e.windows += big.members;
  Rig rig;
  QVERIFY2(rig.start({48, 300}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *plate = nullptr;
  QTRY_VERIFY((plate = plateFor(rig.roster, QStringLiteral("big"))) != nullptr);
  QCOMPARE(itemsNamed(plate, QStringLiteral("taskListRosterMember")).size(), 15);
  QQuickItem *numeral = child(plate, QStringLiteral("taskListRosterOverflow"));
  QVERIFY(numeral != nullptr);
  QVERIFY(numeral->isVisible());
  QCOMPARE(numeral->property("text").toString(), QStringLiteral("+5"));
  QCOMPARE(plate->height(), 7.0 + 8 * 12 + 7 * 4 + 7);
}

void TaskListRosterQmlTests::activeEntryHasStripeFillAndInset() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *active = nullptr;
  QTRY_VERIFY((active = plateFor(rig.roster, QStringLiteral("a"))) != nullptr);
  QQuickItem *rest = plateFor(rig.roster, QStringLiteral("b"));
  QVERIFY(rest != nullptr);
  QQuickItem *activeFill = child(active, QStringLiteral("taskListRosterFill"));
  QQuickItem *restFill = child(rest, QStringLiteral("taskListRosterFill"));
  QVERIFY(activeFill != nullptr && restFill != nullptr);
  // Active: a stripe, a lifted fill and the inset line; rest: none of them.
  QVERIFY(activeFill->property("stripeColor").value<QColor>().alphaF() > 0.99);
  QCOMPARE(activeFill->property("stripeWidth").toReal(), 3.0);
  QVERIFY(activeFill->property("insetColor").value<QColor>().alpha() > 0);
  QCOMPARE(restFill->property("stripeColor").value<QColor>().alpha(), 0);
  QCOMPARE(restFill->property("insetColor").value<QColor>().alpha(), 0);
  QVERIFY(activeFill->property("color").value<QColor>()
          != restFill->property("color").value<QColor>());
  QCOMPARE(activeFill->property("chamfer").toReal(), 6.0);
}

void TaskListRosterQmlTests::containerAlwaysShowsItsStripe() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *quiet = nullptr;
  QTRY_VERIFY((quiet = plateFor(rig.roster, QStringLiteral("g3"))) != nullptr);
  QQuickItem *active = plateFor(rig.roster, QStringLiteral("g6"));
  QVERIFY(active != nullptr);
  const QColor quietStripe =
      child(quiet, QStringLiteral("taskListRosterFill"))->property("stripeColor").value<QColor>();
  const QColor activeStripe =
      child(active, QStringLiteral("taskListRosterFill"))->property("stripeColor").value<QColor>();
  // The container's own colour: 45% alpha at rest, full when active.
  QCOMPARE(quietStripe.red(), QColor(QStringLiteral("#63C7BA")).red());
  QCOMPARE(quietStripe.green(), QColor(QStringLiteral("#63C7BA")).green());
  QVERIFY(qAbs(quietStripe.alphaF() - 0.45) < 0.02);
  QCOMPARE(activeStripe.name(), QColor(QStringLiteral("#E8834A")).name());
  QVERIFY(activeStripe.alphaF() > 0.99);
  // Exactly the active member carries the small cut plate.
  int backed = 0;
  for (QQuickItem *member : itemsNamed(active, QStringLiteral("taskListRosterMember"))) {
    QQuickItem *back = child(member, QStringLiteral("taskListRosterMemberActive"));
    if (back != nullptr && back->isVisible()) {
      ++backed;
      QCOMPARE(member->property("windowId").toString(), QStringLiteral("g6-m3"));
      QCOMPARE(back->property("chamfer").toReal(), 3.0);
    }
  }
  QCOMPARE(backed, 1);
  // A window at rest has no stripe at all.
  QCOMPARE(child(plateFor(rig.roster, QStringLiteral("b")), QStringLiteral("taskListRosterFill"))
               ->property("stripeColor").value<QColor>().alpha(), 0);
}

void TaskListRosterQmlTests::stateTreatments() {
  const Entries e = reviewColumn();
  Rig rig;
  QVERIFY2(rig.start({48, 640}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *minimized = nullptr;
  QTRY_VERIFY((minimized = plateFor(rig.roster, QStringLiteral("min"))) != nullptr);
  QQuickItem *rolled = plateFor(rig.roster, QStringLiteral("roll"));
  QQuickItem *urgent = plateFor(rig.roster, QStringLiteral("urg"));
  QQuickItem *plain = plateFor(rig.roster, QStringLiteral("b"));
  QVERIFY(rolled != nullptr && urgent != nullptr && plain != nullptr);
  QCOMPARE(child(minimized, QStringLiteral("taskListRosterIcon"))->opacity(), 0.5);
  QCOMPARE(child(plain, QStringLiteral("taskListRosterIcon"))->opacity(), 1.0);
  QVERIFY(!child(minimized, QStringLiteral("taskListRosterRolledBar"))->isVisible());
  // Rolled up: dimmed icon plus a 2 px bar.
  QCOMPARE(child(rolled, QStringLiteral("taskListRosterIcon"))->opacity(), 0.5);
  QQuickItem *bar = child(rolled, QStringLiteral("taskListRosterRolledBar"));
  QVERIFY(bar->isVisible());
  QCOMPARE(bar->height(), 2.0);
  // Inside the plate: 3 px below its top edge, 4 px short of its right edge.
  QCOMPARE(bar->mapToItem(rolled, QPointF(0, 0)).y(), 3.0);
  QVERIFY(bar->mapToItem(rolled, QPointF(bar->width(), 0)).x() <= rolled->width() - 4.0);
  QVERIFY(bar->mapToItem(rolled, QPointF(0, 0)).x() > 6.0);
  // Urgent: a stripe in the warning role and the static "!" mark.
  QCOMPARE(child(urgent, QStringLiteral("taskListRosterFill"))->property("stripeColor")
               .value<QColor>().alpha(), 255);
  QVERIFY(child(urgent, QStringLiteral("taskListEntryDockUrgentBadge"))->isVisible());
  QVERIFY(!child(plain, QStringLiteral("taskListEntryDockUrgentBadge"))->isVisible());
}

void TaskListRosterQmlTests::horizontalBarIsOneRow() {
  Entries e;
  e.rows << windowRow(QStringLiteral("a"), QStringLiteral("Terminal"),
                      {{QStringLiteral("active"), true}});
  const Container three = container(QStringLiteral("g3"), 3, QStringLiteral("#63C7BA"), false);
  e.rows << three.entry;
  e.windows += three.members;
  Rig rig;
  QVERIFY2(rig.start({900, 40}, false, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *a = nullptr;
  QTRY_VERIFY((a = plateFor(rig.roster, QStringLiteral("a"))) != nullptr);
  QQuickItem *g3 = plateFor(rig.roster, QStringLiteral("g3"));
  QCOMPARE(a->height(), 32.0);
  QCOMPARE(g3->height(), 32.0);
  QCOMPARE(g3->x() - a->x(), a->width() + 4);
  const auto members = itemsNamed(g3, QStringLiteral("taskListRosterMember"));
  QCOMPARE(members.size(), 3);
  QCOMPARE(members.at(0)->width(), 20.0);
  QCOMPARE(members.at(0)->y(), members.at(2)->y());
  QVERIFY(members.at(1)->x() > members.at(0)->x());
}

void TaskListRosterQmlTests::overflowingColumnScrolls() {
  Entries e;
  for (int i = 0; i < 20; ++i)
    e.rows << windowRow(QStringLiteral("w%1").arg(i), QStringLiteral("Win %1").arg(i));
  Rig rig;
  QVERIFY2(rig.start({48, 200}, true, QStringLiteral("qinda-dark.json"), e.rows,
                     e.windows),
           qPrintable(rig.error));
  QQuickItem *last = nullptr;
  QTRY_VERIFY((last = plateFor(rig.roster, QStringLiteral("w19"))) != nullptr);
  QQuickItem *flickable = nullptr;
  for (QQuickItem *c : rig.roster->childItems())
    if (c->inherits("QQuickFlickable"))
      flickable = c;
  QVERIFY(flickable != nullptr);
  QVERIFY(flickable->property("interactive").toBool());
  QVERIFY(flickable->property("clip").toBool());
  // Keyboard focus on the last plate scrolls it into view.
  last->forceActiveFocus(Qt::TabFocusReason);
  QTRY_VERIFY(flickable->property("contentY").toReal() > 0);
}

void TaskListRosterQmlTests::reviewPictures() {
  const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
  if (dir.isEmpty())
    QSKIP("QINDAQT_REVIEW_DIR is not set");
  QDir().mkpath(dir);
  struct Variant { QString name; QString theme; };
  const QList<Variant> variants{{QStringLiteral("dark"), QStringLiteral("qind-qompany.json")},
                                {QStringLiteral("light"), QStringLiteral("qind-qompany-seawall.json")}};
  const Entries e = reviewColumn();
  for (const Variant &variant : variants) {
    for (bool vertical : {true, false}) {
      Rig rig;
      const QSize size = vertical ? QSize(48, 640) : QSize(900, 40);
      QVERIFY2(rig.start(size, vertical, variant.theme, e.rows, e.windows),
               qPrintable(rig.error));
      QTRY_COMPARE(itemsNamed(rig.roster, QStringLiteral("taskListRosterPlate")).size(),
                   e.rows.size());
      // The rail ground is Tokens.bg.raised: paint it behind the roster.
      QQmlComponent ground(&rig.engine);
      ground.setData(R"qml(
        import QtQuick
        import QindaQt.Tokens 1.0
        Rectangle { color: Tokens.bg.raised }
      )qml", QUrl(QStringLiteral("inline:ground.qml")));
      std::unique_ptr<QObject> groundOwner(ground.create());
      auto *rect = qobject_cast<QQuickItem *>(groundOwner.get());
      QVERIFY(rect != nullptr);
      rect->setParentItem(rig.window->contentItem());
      rect->setZ(-1);
      rect->setSize(size);
      if (vertical) {
        // Hover one of the two plates at rest.
        QQuickItem *hovered = plateFor(rig.roster, QStringLiteral("c"));
        QTest::mouseMove(rig.window.get(), centerIn(hovered, rig.window->contentItem()).toPoint());
      }
      QTest::qWait(300);
      QImage image = rig.window->grabWindow();
      const int scale = qRound(rig.window->effectiveDevicePixelRatio());
      const QString name = QStringLiteral("%1/roster-%2%3-%4x.png")
                               .arg(dir, vertical ? QString() : QStringLiteral("horizontal-"),
                                    variant.name)
                               .arg(scale);
      QVERIFY(image.save(name));
    }
  }
}

QTEST_MAIN(TaskListRosterQmlTests)
#include "tst_task_list_roster_qml.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_probe_scene.h"
#include <QJsonArray>
#include <QProcess>
#include <QTest>
#include <QWindow>
#include <functional>
namespace {
// DescribeScene and rename-tab. This probe owns Voice1, so its own widgets
// are provider surfaces and must be omitted; separate helper processes
// (same binary, --window-helper) supply the listed, non-provider windows.
QJsonObject describe(SceneHarness &h) {
  QTest::qWait(350);
  return h.commandCall("DescribeScene");
}
QJsonObject sceneWhen(SceneHarness &h, const std::function<bool(const QJsonObject &)> &ok) {
  QJsonObject scene;
  for (int i = 0; i < 12; ++i) {
    scene = describe(h);
    if (ok(scene))
      break;
  }
  return scene;
}
QJsonObject byKey(const QJsonArray &rows, const QString &key,
                         const QString &value) {
  for (const auto &row : rows)
    if (row.toObject().value(key).toString() == value)
      return row.toObject();
  return {};
}
QJsonObject tabHolding(const QJsonObject &box, const QString &id) {
  for (const auto &tab : box.value("tabs").toArray())
    for (const auto &w : tab.toObject().value("windowIds").toArray())
      if (w.toString() == id)
        return tab.toObject();
  return {};
}
// Helpers must be gone before their QProcess objects are destroyed.
struct Reaper {
  QProcess *processes;
  ~Reaper() {
    for (int i = 0; i < 3; ++i) {
      processes[i].terminate();
      if (!processes[i].waitForFinished(3000)) {
        processes[i].kill();
        processes[i].waitForFinished(3000);
      }
    }
  }
};
} // namespace
void runSceneChecks(SceneHarness &h, const QStringList &providerTitles) {
  const QString titles[3] = {"Native helper A", "Native helper B",
                             "Native helper C"};
  QString ids[3];
  QStringList own;
  for (const auto &title : providerTitles)
    own.append(h.window(title).value("id").toString());
  auto scene = describe(h);
  QCOMPARE(scene.value("status").toString(), QStringLiteral("accepted"));
  for (const auto &w : scene.value("windows").toArray())
    QVERIFY(!own.contains(w.toObject().value("id").toString()));
  const auto before = scene.value("windows").toArray().size();
  QProcess helpers[3];
  Reaper reaper{helpers};
  for (int i = 0; i < 3; ++i) {
    helpers[i].start(QCoreApplication::applicationFilePath(),
                     {"--window-helper", titles[i]});
    QTRY_VERIFY_WITH_TIMEOUT(h.window(titles[i]).value("active").toBool(),
                             8000);
    ids[i] = h.window(titles[i]).value("id").toString();
  }
  const QJsonObject leafA{{"kind", "window"}, {"id", ids[0]}},
      leafB{{"kind", "window"}, {"id", ids[1]}},
      leafC{{"kind", "window"}, {"id", ids[2]}};
  QCOMPARE(h.submit("place", {{"region", QJsonArray{0, 0, 1.0 / 3, 1}}}, leafA)
               .value("status")
               .toString(),
           QStringLiteral("accepted"));
  QTest::qWait(500);
  const auto capture = h.commandCall("BeginCommand");
  scene = describe(h);
  QCOMPARE(scene.value("status").toString(), QStringLiteral("accepted"));
  QCOMPARE(scene.value("activeWindowId").toString(),
           capture.value("windowId").toString());
  QCOMPARE(scene.value("windows").toArray().size(), before + 3);
  int found = 0;
  for (const auto &entry : scene.value("windows").toArray()) {
    const auto row = entry.toObject();
    QVERIFY(!own.contains(row.value("id").toString()));
    for (const auto &v : row.value("region").toArray())
      QVERIFY(v.toDouble() >= 0 && v.toDouble() <= 1);
    QVERIFY(row.value("menuService").isString());
    QVERIFY(row.value("menuPath").isString());
    for (const auto &id : ids)
      found += row.value("id").toString() == id;
  }
  QCOMPARE(found, 3);
  const auto region = byKey(scene.value("windows").toArray(), "id", ids[0])
                          .value("region")
                          .toArray();
  const double want[4] = {0, 0, 1.0 / 3, 1};
  for (int i = 0; i < 4; ++i)
    QVERIFY(qAbs(region[i].toDouble() - want[i]) <= 0.02);
  QCOMPARE(h.submit("group-tab", {{"destination", leafA}}, leafB)
               .value("status")
               .toString(),
           QStringLiteral("accepted"));
  QString box;
  scene = sceneWhen(h, [&](const QJsonObject &s) {
    box = byKey(s.value("windows").toArray(), "id", ids[0])
              .value("containerId")
              .toString();
    return !box.isEmpty() &&
           byKey(s.value("windows").toArray(), "id", ids[1])
                   .value("containerId")
                   .toString() == box;
  });
  auto group = byKey(scene.value("containers").toArray(), "id", box);
  QCOMPARE(group.value("tabs").toArray().size(), 2);
  QVERIFY(!group.value("renamed").toBool());
  for (int i = 0; i < 2; ++i) {
    const auto tab = group.value("tabs").toArray()[i].toObject();
    QCOMPARE(tab.value("index").toInt(), i + 1);
    QVERIFY(!tab.value("renamed").toBool());
    QCOMPARE(tab.value("windowIds").toArray().size(), 1);
  }
  QVERIFY(!tabHolding(group, ids[0]).isEmpty());
  QVERIFY(!tabHolding(group, ids[1]).isEmpty());
  const auto activeTabHolds = tabHolding(group, ids[0]).value("index").toInt();
  QVERIFY(group.value("activeTab").toInt() >= 1);
  QCOMPARE(h.submit("rename-tab", {{"name", "coding terminal"}}, leafA)
               .value("status")
               .toString(),
           QStringLiteral("accepted"));
  scene = sceneWhen(h, [&](const QJsonObject &s) {
    return tabHolding(byKey(s.value("containers").toArray(), "id", box),
                      ids[0])
        .value("renamed")
        .toBool();
  });
  group = byKey(scene.value("containers").toArray(), "id", box);
  const auto renamed = tabHolding(group, ids[0]);
  const auto other = tabHolding(group, ids[1]);
  QCOMPARE(renamed.value("name").toString(), QStringLiteral("coding terminal"));
  QVERIFY(!other.value("renamed").toBool());
  const auto otherIndex = other.value("index").toInt();
  QCOMPARE(h.submit("rename-tab", {{"name", "logs"}, {"index", otherIndex}},
                  {{"kind", "container"}, {"id", box}})
               .value("status")
               .toString(),
           QStringLiteral("accepted"));
  scene = sceneWhen(h, [&](const QJsonObject &s) {
    return tabHolding(byKey(s.value("containers").toArray(), "id", box),
                      ids[1])
        .value("renamed")
        .toBool();
  });
  group = byKey(scene.value("containers").toArray(), "id", box);
  QCOMPARE(tabHolding(group, ids[1]).value("name").toString(),
           QStringLiteral("logs"));
  QCOMPARE(tabHolding(group, ids[0]).value("name").toString(),
           QStringLiteral("coding terminal"));
  QVERIFY(h.submit("rename-tab", {{"name", "nope"}, {"index", 3}},
                 {{"kind", "container"}, {"id", box}})
              .value("status") != "accepted");
  QCOMPARE(byKey(describe(h).value("containers").toArray(), "id", box), group);
  QCOMPARE(h.submit("rename-tab", {{"name", "solo"}}, leafC)
               .value("status")
               .toString(),
           QStringLiteral("unavailable"));
  const int wanted = tabHolding(group, ids[0]).value("index").toInt();
  QCOMPARE(wanted, activeTabHolds);
  const QJsonObject boxTarget{{"kind", "container"}, {"id", box}};
  const auto activeTab = [&](const QJsonObject &s) {
    return byKey(s.value("containers").toArray(), "id", box)
        .value("activeTab")
        .toInt();
  };
  // An already-active page is a refused no-op, so only switch from a
  // different tab; the final activation must really change the active tab.
  QList<int> steps;
  if (activeTab(scene) == wanted)
    steps.append(3 - wanted);
  steps.append(wanted);
  for (const int index : steps) {
    QCOMPARE(h.submit("activate-tab", {{"index", index}}, boxTarget)
                 .value("status")
                 .toString(),
             QStringLiteral("accepted"));
    scene = sceneWhen(h, [&](const QJsonObject &s) { return activeTab(s) == index; });
    QCOMPARE(activeTab(scene), index);
  }
  h.setConsent(false);
  QTest::qWait(700);
  const auto denied = describe(h);
  QCOMPARE(denied.value("status").toString(), QStringLiteral("denied"));
  QVERIFY(!denied.contains("windows"));
  h.setConsent(true);
  QTest::qWait(700);
}

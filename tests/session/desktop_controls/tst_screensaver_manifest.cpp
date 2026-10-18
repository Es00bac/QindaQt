// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/session/desktop_controls/screensaver_manifest.h>
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>
using namespace QindaQt::Session::DesktopControls;
namespace {
bool trusted(const QString &) { return true; }
QJsonObject document() {
  return {{"schemaVersion", 1}, {"id", "example"}, {"name", "Example"}, {"scene", "Scene.qml"},
      {"lockScreen", true}, {"telemetryRequired", true}, {"configuration", QJsonArray{
      QJsonObject{{"key", "quality"}, {"label", "Quality"}, {"type", "choice"}, {"choices", QJsonArray{"quiet", "smooth"}}, {"default", "quiet"}}}}};
}
QString put(const QString &root, const QJsonObject &json) {
  QDir().mkpath(root); QFile scene(root + "/Scene.qml"); if (!scene.open(QIODevice::WriteOnly)) return {};
  scene.write("import QtQuick\nItem {}\n"); scene.close();
  QFile manifest(root + "/manifest.json"); if (!manifest.open(QIODevice::WriteOnly)) return {};
  manifest.write(QJsonDocument(json).toJson()); return manifest.fileName();
}
}
class ScreensaverManifestTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void fixedRunnerAndDeclaredOptions() {
    QTemporaryDir temp; const auto file = put(temp.path() + "/example", document());
    const auto entry = loadScreensaverManifest(file, trusted); QVERIFY(entry);
    QCOMPARE(entry->token, "example"); QVERIFY(entry->executable.endsWith("/qindaqt-screensaver"));
    QCOMPARE(entry->arguments, (QStringList{"--saver", "example", "--screensaver"}));
    QVERIFY(entry->telemetryRequired); QVERIFY(entry->showsOnLockScreen); QCOMPARE(entry->configuration.size(), 1);
    QVERIFY(!loadScreensaverManifest(file, rootManagedScreensaverFile)); // User-owned fixture cannot enter the locker.
  }
  void rejectsPathsCommandsAndMalformedFields() {
    QTemporaryDir temp;
    for (const auto &changes : {QJsonObject{{"scene", "../outside.qml"}}, QJsonObject{{"scene", "/tmp/other.qml"}},
        QJsonObject{{"executable", "evil"}}, QJsonObject{{"configuration", "bad"}},
        QJsonObject{{"id", "../bad"}}, QJsonObject{{"lockScreen", "yes"}}, QJsonObject{{"schemaVersion", 2}}}) {
      auto json = document(); for (auto it = changes.begin(); it != changes.end(); ++it) json.insert(it.key(), it.value());
      QVERIFY(!loadScreensaverManifest(put(temp.path() + "/example", json), trusted));
    }
    QFile outside(temp.path() + "/outside.qml"); QVERIFY(outside.open(QIODevice::WriteOnly)); outside.write("Item {}"); outside.close();
    auto json = document(); json.insert("scene", "escape.qml"); const auto file = put(temp.path() + "/example", json);
    QVERIFY(QFile::link(outside.fileName(), temp.path() + "/example/escape.qml"));
    QVERIFY(!loadScreensaverManifest(file, trusted));
  }
  void rejectsInvalidAndUnboundedOptions() {
    QTemporaryDir temp;
    for (const auto &rows : {QJsonArray{QJsonObject{{"key", "command"}, {"label", "Run"}, {"type", "string"}, {"default", "evil"}}},
        QJsonArray{QJsonObject{{"key", "rate"}, {"label", "Rate"}, {"type", "integer"}, {"minimum", 1}, {"maximum", 60}, {"default", 61}}},
        QJsonArray{QJsonObject{{"key", "telemetry"}, {"label", "Hidden"}, {"type", "choice"}, {"choices", QJsonArray{"a"}}, {"default", "b"}}}}) {
      auto json = document(); json.insert("configuration", rows);
      QVERIFY(!loadScreensaverManifest(put(temp.path() + "/example", json), trusted));
    }
  }
  void catalogPrecedenceAndFolderIdentity() {
    QTemporaryDir first, second; auto json = document();
    QVERIFY(!put(first.path() + "/example", json).isEmpty()); json.insert("name", "Later"); put(second.path() + "/example", json);
    put(first.path() + "/wrong-folder", json);
    DesktopEntryScreensaverCatalog catalog({}, {first.path(), second.path()}, trusted);
    const auto entries = catalog.entries(); QCOMPARE(entries.size(), 1); QCOMPARE(entries.first().name, "Example");
  }
  void boundedLargerSceneSelection() {
    QTemporaryDir temp;
    for (int count : {21,32,33}) {
      QJsonArray choices;
      for (int i=0;i<count;++i) choices.append(QStringLiteral("scene-%1").arg(i));
      auto json=document();
      json.insert("configuration",QJsonArray{QJsonObject{{"key","setting"},{"label","Scene"},{"type","choice"},
          {"choices",choices},{"default","scene-0"}}});
      const auto result=loadScreensaverManifest(put(temp.path()+"/example",json),trusted);
      QCOMPARE(result.has_value(),count<=32);
    }
  }
};
QTEST_GUILESS_MAIN(ScreensaverManifestTests)
#include "tst_screensaver_manifest.moc"

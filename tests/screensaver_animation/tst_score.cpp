// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_animation/score.h>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QFile>
#include <QtTest>
#include <limits>
using namespace QindaQt::Animation;
namespace {
QJsonObject document() {
  return QJsonDocument::fromJson(R"({"schemaVersion":1,"cadence":24,"shots":[
    {"id":"M01","scene":"market","name":"Offer","duration":2,"tracks":{
      "hand.x":{"keys":[[0,0,"linear"],[2,100]]},
      "camera.x":{"clock":"continuous","keys":[[0,0,"linear"],[2,100]]},
      "grip":{"keys":[[0,0,"hold"],[1,1,"hold"],[2,0]]}}},
    {"id":"B01","scene":"bridge","name":"Cross","duration":1,"tracks":{"hand.x":{"keys":[[0,500]]}}},
    {"id":"M02","scene":"market","name":"Take","duration":1,"tracks":{"hand.x":{"keys":[[0,100]]}}}
    ]})").object();
}
}
class ScoreTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void drawingInspectionSamplesEveryChannelAtTheSameClockWithoutSeeking() {
    Score score; auto doc=document(); auto shots=doc.value("shots").toArray(); auto first=shots[0].toObject();
    auto tracks=first.value("tracks").toObject();
    tracks["scene.seconds"]=QJsonObject{{"clock","continuous"},{"keys",QJsonArray{QJsonArray{0,10,"smooth"},QJsonArray{2,14}}}};
    first["tracks"]=tracks; shots[0]=first; doc["shots"]=shots; QVERIFY(score.replaceDocument(doc));
    score.setSeconds(.25); const auto original=score.pose(); QSignalSpy frameSignals(&score,&Score::frameChanged);
    const auto inspected=score.poseAtTrackValue("scene.seconds",12);
    QCOMPARE(inspected.value("camera.x").toDouble(),50.0);
    QCOMPARE(inspected.value("hand.x").toDouble(),50.0);
    QCOMPARE(inspected.value("grip").toInt(),1);
    QCOMPARE(score.pose(),original); QCOMPARE(score.seconds(),.25); QCOMPARE(frameSignals.size(),0);
    QVERIFY(score.poseAtTrackValue("scene.seconds",9).isEmpty());
    QVERIFY(score.poseAtTrackValue("scene.seconds",std::numeric_limits<double>::quiet_NaN()).isEmpty());
    QVERIFY(score.poseAtTrackValue("hand.x",50).isEmpty());
    auto clock=tracks.value("scene.seconds").toObject(); clock["keys"]=QJsonArray{QJsonArray{0,14,"out"},QJsonArray{2,10}};
    tracks["scene.seconds"]=clock; first["tracks"]=tracks; shots[0]=first; doc["shots"]=shots; QVERIFY(score.replaceDocument(doc));
    const auto backwards=score.poseAtTrackValue("scene.seconds",11);
    QVERIFY(std::abs(backwards.value("camera.x").toDouble()-50)<.00001);
    clock["keys"]=QJsonArray{QJsonArray{0,10,"hold"},QJsonArray{2,14}};
    tracks["scene.seconds"]=clock; first["tracks"]=tracks; shots[0]=first; doc["shots"]=shots; QVERIFY(score.replaceDocument(doc));
    QVERIFY(score.poseAtTrackValue("scene.seconds",12).isEmpty());
  }
  void prefetchFollowsTheEditAndIncludesDistinctViewpoints() {
    Score score; auto doc=document(); auto rows=doc.value("shots").toArray();
    auto first=rows[0].toObject(); first["layout"]="wide"; rows[0]=first;
    auto second=rows[1].toObject(); second["scene"]="market"; second["layout"]="reverse"; rows[1]=second;
    auto third=rows[2].toObject(); third["layout"]="wide"; rows[2]=third; doc["shots"]=rows;
    QVERIFY(score.replaceDocument(doc)); QCOMPARE(score.upcomingShot().value("layout").toString(),"reverse");
    score.setSeconds(2); QCOMPARE(score.upcomingShot().value("id").toString(),"M02");
    score.setSeconds(3); QCOMPARE(score.upcomingShot().value("id").toString(),"B01");
    score.setSetting("absent"); QVERIFY(score.upcomingShot().isEmpty());
    first["layout"]="../escape"; rows[0]=first; doc["shots"]=rows; QVERIFY(!score.replaceDocument(doc));
  }
  void exactCutsAndLoopHaveNoEmptyFrame() {
    Score score; QVERIFY(score.replaceDocument(document())); QCOMPARE(score.duration(), 4.0);
    score.setSeconds(1.999); QCOMPARE(score.shot().value("id").toString(), "M01");
    score.setSeconds(2); QCOMPARE(score.shot().value("id").toString(), "B01"); QCOMPARE(score.localSeconds(), 0.0);
    score.setSeconds(3); QCOMPARE(score.shot().value("id").toString(), "M02");
    score.setSeconds(4); QCOMPARE(score.shot().value("id").toString(), "M01");
    score.setSeconds(40000002); QCOMPARE(score.shot().value("id").toString(), "B01");
  }
  void celCadenceDoesNotQuantizeCameraAndHoldsActuallyHold() {
    Score score; QVERIFY(score.replaceDocument(document())); score.setSeconds(0.021);
    QCOMPARE(score.pose().value("hand.x").toDouble(), 0.0);
    QCOMPARE(score.pose().value("camera.x").toDouble(), 1.05);
    score.setSeconds(0.999); QCOMPARE(score.pose().value("grip").toInt(), 0);
    score.setSeconds(1); QCOMPARE(score.pose().value("grip").toInt(), 1);
  }
  void fixedSettingKeepsItsOwnCutsAndDuration() {
    Score score; QVERIFY(score.replaceDocument(document())); score.setSetting("market"); QCOMPARE(score.duration(), 3.0);
    score.setSeconds(2); QCOMPARE(score.shot().value("id").toString(), "M02");
    score.setSeconds(3); QCOMPARE(score.shot().value("id").toString(), "M01");
    score.setSetting("absent"); QCOMPARE(score.shotIndex(), -1); QVERIFY(score.pose().isEmpty());
    score.setSetting("cycle"); QCOMPARE(score.duration(), 4.0);
  }
  void invalidReplacementRetainsWholePreviousGeneration() {
    Score score; const auto original = document(); QVERIFY(score.replaceDocument(original));
    auto bad = original; bad["cadence"] = 23; QVERIFY(!score.replaceDocument(bad)); QVERIFY(score.valid());
    QCOMPARE(score.document(), original); QVERIFY(!score.error().isEmpty());
    auto shots = original.value("shots").toArray(); shots[1] = shots[0]; bad = original; bad["shots"] = shots;
    QVERIFY(!score.replaceDocument(bad)); QCOMPARE(score.document(), original);
    score.setSeconds(std::numeric_limits<double>::infinity()); QCOMPARE(score.seconds(), 0.0);
    score.setSeconds(-1); QCOMPARE(score.seconds(), 0.0);
  }
  void malformedKeysAndUnboundedInputsAreRejected() {
    Score score; auto doc = document(); auto shots = doc.value("shots").toArray(); auto first = shots[0].toObject();
    auto tracks = first.value("tracks").toObject();
    for (const QByteArray &bad : {QByteArray(R"({"keys":[[1,2],[0,3]]})"), QByteArray(R"({"keys":[[0,1],[0,2]]})"),
        QByteArray(R"({"keys":[[0,1,"rubber"]]})"), QByteArray(R"({"keys":[[3,1]]})"), QByteArray(R"({"clock":"network","keys":[[0,1]]})")}) {
      tracks["hand.x"] = QJsonDocument::fromJson(bad).object(); first["tracks"] = tracks; shots[0] = first; doc["shots"] = shots;
      QVERIFY(!score.replaceDocument(doc));
    }
    doc = document(); doc["shots"] = QJsonArray{}; QVERIFY(!score.replaceDocument(doc));
  }
  void sourcesAreLocalAndFailedReloadRetainsScore() {
    QTemporaryDir directory; QVERIFY(directory.isValid()); QFile file(directory.filePath("score.json"));
    QVERIFY(file.open(QIODevice::WriteOnly)); file.write(QJsonDocument(document()).toJson()); file.close();
    Score score; score.setSource(QUrl::fromLocalFile(file.fileName())); QVERIFY(score.valid());
    score.setSource(QUrl("https://example.invalid/score.json")); QVERIFY(score.valid()); QVERIFY(!score.error().isEmpty());
    QCOMPARE(score.duration(), 4.0);
  }
};
QTEST_GUILESS_MAIN(ScoreTests)
#include "tst_score.moc"

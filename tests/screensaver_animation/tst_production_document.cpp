// SPDX-License-Identifier: GPL-3.0-or-later
#include "production_document.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
namespace {
QByteArray read(const QString &path) { QFile f(path); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{}; }
bool write(const QString &path,const QByteArray &bytes) { QFile f(path); return f.open(QIODevice::WriteOnly) && f.write(bytes)==bytes.size(); }
bool fixture(const QString &root) {
  if (!QDir().mkpath(root+"/city")) return false;
  QJsonArray scenes,shots; QImage image(640,480,QImage::Format_RGB32); image.fill(Qt::darkGray);
  for (int i=1;i<=20;++i) {
    const auto id=QString::number(i).rightJustified(2,'0')+"-place";
    if (!image.save(root+"/city/"+id+".png")) return false;
    QJsonObject scene{{"id",id},{"title","Place "+QString::number(i)},{"image",id+".png"},{"duration",8},
      {"corners",QJsonArray{QJsonArray{20,20},QJsonArray{220,20},QJsonArray{220,140},QJsonArray{20,140}}}};
    if (i==1) scene["action"]=QJsonObject{{"name","Actor"},{"source",id+".png"},{"x",100},{"y",100},{"scale",1},
      {"rotation",-12},{"channels",QJsonObject{{"x","actor.x"},{"rotation","actor.angle"}}},
      {"cels",QJsonArray{QJsonObject{{"crop",QJsonArray{0,0,128,256}},{"pin",QJsonArray{0,0}}},QJsonObject{{"crop",QJsonArray{128,0,128,256}},{"pin",QJsonArray{0,0}}}}},
      {"exposures",QJsonArray{QJsonArray{0,0}}}};
    scenes.append(scene); shots.append(QJsonObject{{"id",id},{"scene",id},{"duration",8},{"tracks",QJsonObject{}}});
  }
  return write(root+"/city/scenes.json",QJsonDocument(scenes).toJson()) && write(root+"/city/SceneIndex.js","original-index\n")
      && write(root+"/manifest.json","{}\n") && write(root+"/score.json",QJsonDocument(QJsonObject{{"schemaVersion",1},{"cadence",24},{"shots",shots}}).toJson());
}
}
class ProductionDocumentTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void refusesSymlinkedSourceWithoutChangingTheLinkOrTarget() {
    QTemporaryDir temp; QVERIFY(fixture(temp.path()));
    const auto source=temp.filePath("city/scenes.json"),target=temp.filePath("original.json");
    QVERIFY(QFile::rename(source,target)); QVERIFY(QFile::link(target,source)); QVERIFY(QFileInfo(source).isSymLink());
    const auto original=read(target);
    ProductionDocument doc(temp.path(),QStringLiteral(PRODUCTION_SCRIPT)); doc.select("01-place","");
    QVERIFY(doc.expose(20,1)); QVERIFY(!doc.save()); QVERIFY(doc.error().contains("symlink"));
    QVERIFY(doc.modified()); QVERIFY(QFileInfo(source).isSymLink()); QCOMPARE(read(target),original);
  }
  void validatesBeforeSavingAndRoundTripsExposureRegistrationWithoutTouchingArtOrScore() {
    QTemporaryDir temp; QVERIFY(temp.isValid()); QVERIFY(fixture(temp.path()));
    ProductionDocument doc(temp.path(),QStringLiteral(PRODUCTION_SCRIPT)); QVERIFY(doc.available());
    QSignalSpy assets(&doc,&ProductionDocument::assetsChanged);
    doc.select("01-place",""); doc.select("02-place",""); doc.select("01-place","");
    QCOMPARE(assets.size(),0); QCOMPARE(doc.performers(),QStringList{"Actor"}); QCOMPARE(doc.durationFrames(),192);
    const auto source=read(temp.filePath("city/scenes.json")),score=read(temp.filePath("score.json"));
    const auto png=QCryptographicHash::hash(read(temp.filePath("city/01-place.png")),QCryptographicHash::Sha256);
    QVERIFY(!doc.removeExposure(0)); QVERIFY(!doc.expose(-1,0)); QVERIFY(!doc.registerDrawing(0,0,0,0));
    QVERIFY(doc.expose(10,1)); QVERIFY(doc.registerDrawing(1,50,70,1.25)); QVERIFY(doc.place(120,140,.7,true));
    QVERIFY(!doc.bindMotion("opacity","actor.x")); QVERIFY(!doc.bindMotion("x","../invalid"));
    QVERIFY(!doc.orient(181)); QVERIFY(doc.orient(-24));
    QVERIFY(doc.bindMotion("x","actor.slide")); QVERIFY(doc.bindMotion("y","actor.drop"));
    QVERIFY(doc.bindMotion("y",QString{}));
    QCOMPARE(doc.sheet()[0].toMap().value("hold").toInt(),10);
    QVERIFY(doc.setCorner(2,1000,140)); QSignalSpy saved(&doc,&ProductionDocument::saved);
    QVERIFY(doc.save()); QTRY_COMPARE_WITH_TIMEOUT(saved.size(),1,5000); QVERIFY(!saved[0][0].toBool());
    QVERIFY(doc.modified()); QVERIFY(!doc.error().isEmpty()); QCOMPARE(read(temp.filePath("city/scenes.json")),source);
    QCOMPARE(read(temp.filePath("city/SceneIndex.js")),QByteArray("original-index\n"));
    QVERIFY(doc.setCorner(2,220,140)); QVERIFY(doc.save()); QTRY_COMPARE_WITH_TIMEOUT(saved.size(),2,5000);
    QVERIFY2(saved[1][0].toBool(),qPrintable(doc.error())); QVERIFY(!doc.modified());
    const auto restored=QJsonDocument::fromJson(read(temp.filePath("city/scenes.json"))).array()[0].toObject().value("action").toObject();
    QCOMPARE(restored.value("exposures").toArray()[1].toArray(),(QJsonArray{10,1}));
    QCOMPARE(restored.value("cels").toArray()[1].toObject().value("pin").toArray(),(QJsonArray{50,70}));
    QCOMPARE(restored.value("cels").toArray()[1].toObject().value("scale").toDouble(),1.25);
    QCOMPARE(restored.value("layer").toString(),QString("front"));
    QCOMPARE(restored.value("rotation").toInt(),-24);
    QCOMPARE(restored.value("channels").toObject(),(QJsonObject{{"x","actor.slide"},{"rotation","actor.angle"}}));
    QCOMPARE(read(temp.filePath("score.json")),score);
    QCOMPARE(QCryptographicHash::hash(read(temp.filePath("city/01-place.png")),QCryptographicHash::Sha256),png);
    ProductionDocument reopened(temp.path(),QStringLiteral(PRODUCTION_SCRIPT)); reopened.select("01-place","");
    QCOMPARE(reopened.sheet(),doc.sheet()); QCOMPARE(reopened.drawings(),doc.drawings()); QVERIFY(!reopened.modified());
  }
  void keepsTheDraftAndRefusesToOverwriteAnExternalSourceEdit() {
    QTemporaryDir temp; QVERIFY(fixture(temp.path()));
    ProductionDocument doc(temp.path(),QStringLiteral(PRODUCTION_SCRIPT)); doc.select("01-place",""); QVERIFY(doc.expose(20,1));
    const auto external=read(temp.filePath("city/scenes.json"))+"\n "; QVERIFY(write(temp.filePath("city/scenes.json"),external));
    QVERIFY(!doc.save()); QVERIFY(doc.modified()); QVERIFY(!doc.busy()); QVERIFY(doc.error().contains("changed on disk"));
    QCOMPARE(read(temp.filePath("city/scenes.json")),external); QCOMPARE(doc.sheet().size(),2);
    QCOMPARE(read(temp.filePath("city/SceneIndex.js")),QByteArray("original-index\n"));
  }
};
QTEST_MAIN(ProductionDocumentTests)
#include "tst_production_document.moc"

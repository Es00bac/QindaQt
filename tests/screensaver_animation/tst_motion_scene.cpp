// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/screensaver_animation/score.h>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJSEngine>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QSet>
#include <QVector4D>
#include <QtTest>
#include <memory>
#include <cmath>

namespace {
QQuickItem *visual(QQuickItem *root,const QString &name) {
  if (root->objectName()==name && (!name.startsWith("scene.") || root->opacity()>0.9)) return root;
  for (auto *child:root->childItems()) if (auto *found=visual(child,name)) return found;
  return nullptr;
}
QVariantMap map(const QVariant &value) {
  return value.metaType()==QMetaType::fromType<QJSValue>() ? value.value<QJSValue>().toVariant().toMap() : value.toMap();
}
QObject *object(const QVariant &value) {
  return value.metaType()==QMetaType::fromType<QJSValue>() ? value.value<QJSValue>().toQObject() : value.value<QObject *>();
}
QVariantMap readings() {
  return {{"cpuUsagePercent",23.0},{"cpuTemperatureCelsius",54.0},{"memoryUsedBytes",4.0*1073741824},
      {"memoryTotalBytes",16.0*1073741824},{"batteryPercent",67.0},
      {"gpus",QVariantList{QVariantMap{{"usagePercent",31.0},{"temperatureCelsius",49.0}}}}};
}
}
class MotionSceneTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void peopleStayRegisteredAndShareOneTextureDuringLayerInspection() {
    QindaQt::Animation::registerTypes(); QQuickView view; view.resize(1280,720);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml"))); view.show();
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    root->setProperty("configuration",QVariantMap{{"setting","03-skybridge"}});
    root->setProperty("seconds",2.0);
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    auto *shot=qobject_cast<QQuickItem *>(object(root->property("activeShot"))); QVERIFY(shot);
    QCOMPARE(shot->property("peopleLayerCount").toInt(),4);
    QCOMPARE(shot->property("peopleSourceCount").toInt(),1);
    auto *first=visual(shot,"person.woman-at-rail"),*second=visual(shot,"person.tall-cyborg");
    QVERIFY(first); QVERIFY(second);
    QCOMPARE(first->property("source"),second->property("source"));
    for (auto *person:{first,second}) {
      auto *provider=person->findChild<QQuickItem *>("mask.fill-provider"); QVERIFY(provider);
      QVERIFY(provider->parentItem());
      QCOMPARE(provider->parentItem()->objectName(),QStringLiteral("mask.shape"));
      QCOMPARE(provider->property("source"),person->property("source"));
      QVERIFY(provider->property("cache").toBool());
    }
    for (const auto mode:{"all","environment","people"}) {
      root->setProperty("artworkLayers",QString::fromLatin1(mode)); QCoreApplication::processEvents();
      QCOMPARE(first->isVisible(),QString::fromLatin1(mode)!="environment");
      QCOMPARE(second->isVisible(),first->isVisible());
      QCOMPARE(first->position(),QPointF(0,0)); QCOMPARE(first->scale(),1.0); QCOMPARE(first->rotation(),0.0);
      QVERIFY(root->property("assetsReady").toBool());
    }
    root->setProperty("artworkLayers","all");
    root->setProperty("configuration",QVariantMap{{"setting","20-control-cab"}});
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    shot=qobject_cast<QQuickItem *>(object(root->property("activeShot"))); QVERIFY(shot);
    auto *body=visual(shot,"person.driver-body"); QVERIFY(body);
    root->setProperty("artworkLayers","environment"); QCoreApplication::processEvents();
    QVERIFY(!body->isVisible()); QVERIFY(root->property("assetsReady").toBool());
    root->setProperty("artworkLayers","people"); QCoreApplication::processEvents();
    QVERIFY(body->isVisible());
  }
  void localJointStaysInRegisteredPinSpaceAcrossReplacementDrawings() {
    QindaQt::Animation::registerTypes(); QQuickView view;
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/city/DrawingPerformance.qml")));
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    const QVariantMap first{{"crop",QVariantList{0,0,200,300}},{"pin",QVariantList{50,75}},{"scale",1.1}};
    const QVariantMap second{{"crop",QVariantList{200,0,200,300}},{"pin",QVariantList{55,80}},{"scale",1.2}};
    root->setProperty("performance",QVariantMap{{"name","Bend fixture"},{"source","01-night-kitchen.png"},
      {"x",200.0},{"y",300.0},{"scale",.5},{"cels",QVariantList{first,second}},
      {"exposures",QVariantList{QVariantList{0,0},QVariantList{24,1}}},
      {"channels",QVariantMap{{"bend","elbow.bend"}}},
      {"deformation",QVariantMap{{"pivot",QVariantList{-30,10}},{"transition",QVariantList{-40,20,-50,10}}}}});
    view.show(); QTRY_VERIFY_WITH_TIMEOUT(root->property("ready").toBool(),3000);
    root->setProperty("pose",QVariantMap{{"elbow.bend",25.0}});
    auto *level=root->findChild<QQuickItem *>("acting.drawings"); QVERIFY(level);
    auto *bend=level->findChild<QQuickItem *>("drawing.bend"); QVERIFY(bend);
    QCOMPARE(level->property("joint").value<QVector4D>(),QVector4D(-30,10,10,1));
    for (const double seconds:{0.0,1.0}) {
      root->setProperty("seconds",seconds); QCoreApplication::processEvents();
      const auto bounds=bend->property("currentRect").value<QVector4D>();
      QVERIFY(std::abs(double(bounds.x())-(seconds==0 ? -55.0 : -66.0))<.001);
      const QPointF pixel(-30-bend->x(),10-bend->y());
      QVERIFY(QLineF(bend->mapToItem(root,pixel),QPointF(185,305)).length()<.001);
    }
    root->setProperty("reducedMotion",true); QCoreApplication::processEvents();
    QCOMPARE(level->property("joint").value<QVector4D>(),QVector4D(-30,10,0,0));
    QVERIFY(!level->property("bending").toBool());
  }
  void frozenExposurePreviewUsesTheSameSpatialPoseAndReportsAnUnmappedFrame() {
    QindaQt::Animation::registerTypes(); QQuickView view; view.resize(1280,720);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml"))); view.show();
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    auto *score=root->findChild<QindaQt::Animation::Score *>("director.score"); QVERIFY(score);
    double contactStart=0,contactDuration=0;
    for (const auto &entry:score->document().value("shots").toArray()) {
      const auto shot=entry.toObject();
      if (shot.value("id").toString()==QStringLiteral("NC01-contact")) { contactDuration=shot.value("duration").toDouble(); break; }
      contactStart+=shot.value("duration").toDouble();
    }
    QVERIFY(contactDuration>2.4);
    const double contactTime=contactStart+2.4;
    root->setProperty("seconds",contactTime);
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    const auto expected=score->poseAtTrackValue("scene.seconds",12.0); QVERIFY(!expected.isEmpty());
    root->setProperty("performancePreviewSeconds",12.0);
    auto *shot=object(root->property("activeShot")); QVERIFY(shot);
    QCOMPARE(map(shot->property("actingPose")),expected);
    QCOMPARE(shot->property("seconds").toDouble(),12.0);
    QVERIFY(root->property("performancePreviewError").toString().isEmpty());
    QCOMPARE(root->property("seconds").toDouble(),contactTime);
    root->setProperty("seconds",contactStart+contactDuration+.5); QCoreApplication::processEvents();
    QVERIFY(!root->property("performancePreviewError").toString().isEmpty());
    root->setProperty("seconds",contactTime); QCoreApplication::processEvents();
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    QVERIFY(root->property("performancePreviewError").toString().isEmpty());
    shot=object(root->property("activeShot")); QVERIFY(shot);
    root->setProperty("performancePreviewSeconds",3.0);
    QVERIFY(!root->property("performancePreviewError").toString().isEmpty());
    QVERIFY(map(shot->property("actingPose")).isEmpty());
    root->setProperty("performancePreviewSeconds",-1.0);
    QVERIFY(root->property("performancePreviewError").toString().isEmpty());
    QVERIFY(map(shot->property("actingPose")).contains("contact.cook.bend"));
  }
  void rigidMotionPreservesTheRegisteredContactPin() {
    QindaQt::Animation::registerTypes(); QQmlEngine engine;
    QQmlComponent component(&engine,QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/city/DrawingPerformance.qml")));
    std::unique_ptr<QObject> object(component.create()); QVERIFY2(object,qPrintable(component.errorString()));
    auto *root=qobject_cast<QQuickItem *>(object.get()); QVERIFY(root);
    const QVariantMap cel{{"crop",QVariantList{0,0,200,300}},{"pin",QVariantList{50,75}},{"scale",1.1}};
    const QVariantMap performance{{"name","Contact fixture"},{"source","01-night-kitchen.png"},
      {"x",200.0},{"y",300.0},{"scale",.5},{"cels",QVariantList{cel}},
      {"exposures",QVariantList{QVariantList{0,0}}},
      {"channels",QVariantMap{{"x","hand.x"},{"y","hand.y"},{"rotation","hand.angle"},{"scale","hand.scale"}}}};
    root->setProperty("performance",performance);
    root->setProperty("pose",QVariantMap{{"hand.x",20.0},{"hand.y",-10.0},{"hand.angle",30.0},{"hand.scale",1.2}});
    QTRY_VERIFY_WITH_TIMEOUT(root->property("ready").toBool(),3000);
    auto *level=root->findChild<QQuickItem *>("acting.drawings"); QVERIFY(level);
    QQuickItem *image=nullptr;
    for (auto *child:level->childItems()) if (child->property("sourceClipRect").isValid()) { image=child; break; }
    QVERIFY(image); QCOMPARE(image->property("sourceClipRect").toRectF(),QRectF(0,0,200,300));
    QVERIFY(QLineF(image->mapToItem(root,QPointF(50,75)),QPointF(220,290)).length()<.001);
    root->setProperty("reducedMotion",true);
    QVERIFY(QLineF(image->mapToItem(root,QPointF(50,75)),QPointF(200,300)).length()<.001);
  }
  void oneSeekAtAViewBoundaryPresentsThatExactView() {
    QindaQt::Animation::registerTypes(); QQuickView view; view.resize(1280,720);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml"))); view.show();
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    auto *score=root->findChild<QindaQt::Animation::Score *>("director.score"); QVERIFY(score);
    QJsonArray cuts; const QStringList layouts{"","customer","hands"};
    for (int i=0;i<layouts.size();++i) cuts.append(QJsonObject{{"id",QString("view%1").arg(i)},
      {"scene","01-night-kitchen"},{"layout",layouts[i]},{"duration",1.0},{"tracks",QJsonObject{}}});
    auto doc=score->document(); doc["shots"]=cuts; QVERIFY(score->replaceDocument(doc));
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    for (int i=1;i<layouts.size();++i) {
      root->setProperty("seconds",double(i)); QCoreApplication::processEvents();
      QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
      auto *active=object(root->property("activeShot")); QVERIFY(active);
      QCOMPARE(active->property("assetKey").toString(),"01-night-kitchen/"+layouts[i]);
    }
  }
  void reorderedEditorialCutsUseReadyAssetsWithoutABlackCover() {
    QindaQt::Animation::registerTypes(); QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(1280,720);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml"))); view.show();
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    auto *score=root->findChild<QindaQt::Animation::Score *>("director.score"); QVERIFY(score);
    auto doc=score->document(); QJsonArray cuts;
    const QStringList sequence{"01-night-kitchen","03-skybridge","01-night-kitchen"};
    for (int i=0;i<sequence.size();++i) cuts.append(QJsonObject{{"id",QString("reorder%1").arg(i)},
        {"scene",sequence[i]},{"duration",1.0},{"tracks",QJsonObject{}}});
    doc["shots"]=cuts; QVERIFY(score->replaceDocument(doc));
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    QTRY_VERIFY_WITH_TIMEOUT(root->property("prefetchReady").toBool(),3000);
    for (double t:{1.0,2.0,3.0}) {
      root->setProperty("seconds",t); QCoreApplication::processEvents();
      QVERIFY(root->property("assetsReady").toBool());
      auto *cover=visual(root,"artwork.unready"); QVERIFY(cover); QVERIFY(!cover->isVisible());
    }
  }
  void projectedGlassFollowsAllFourAuthoredCorners() {
    QindaQt::Animation::registerTypes(); QQmlEngine engine;
    QQmlComponent component(&engine,QUrl("qrc:/qindaqt/animation/ProjectedSurface.qml"));
    std::unique_ptr<QObject> object(component.create()); QVERIFY2(object,qPrintable(component.errorString()));
    auto *root=qobject_cast<QQuickItem *>(object.get()); QVERIFY(root);
    const QList<QPointF> corners{{307,99},{649,159},{638,443},{285,394}};
    QVariantList points; for (const auto &p:corners) points.append(p);
    root->setProperty("corners",points); QVERIFY(root->property("valid").toBool());
    auto *plane=root->findChild<QQuickItem *>("projected.plane"); QVERIFY(plane);
    const QList<QPointF> source{{0,0},{640,0},{640,360},{0,360}};
    for (int i=0;i<4;++i) {
      const auto actual=plane->mapToItem(root,source[i]);
      QVERIFY2(QLineF(actual,corners[i]).length()<0.1,qPrintable(QStringLiteral("corner%1 is %2,%3").arg(i).arg(actual.x()).arg(actual.y())));
    }
    root->setProperty("corners",QVariantList{QPointF(1,1),QPointF(1,1),QPointF(1,1),QPointF(1,1)});
    QVERIFY(!root->property("valid").toBool());
  }
  void heldTorsoRequiresRegisteredDrawingCrops() {
    QindaQt::Animation::registerTypes(); QQmlEngine engine;
    QQmlComponent component(&engine,QUrl("qrc:/qindaqt/animation/PaintedLevel.qml"));
    std::unique_ptr<QObject> object(component.create()); QVERIFY2(object,qPrintable(component.errorString()));
    object->setProperty("source",QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/city/01-night-kitchen-acting.png")));
    object->setProperty("drawingCount",2); object->setProperty("animatedRegion",QRectF(60,-40,300,260));
    const QVariantMap first{{"crop",QVariantList{30,0,378,512}},{"pin",QVariantList{0,0}}};
    QVariantMap second{{"crop",QVariantList{414,0,377,512}},{"pin",QVariantList{0,0}}};
    object->setProperty("cels",QVariantList{first,second});
    QVERIFY(!object->property("regionRegistered").toBool()); QVERIFY(object->property("failed").toBool());
    second["crop"]=QVariantList{414,0,378,512}; object->setProperty("cels",QVariantList{first,second});
    QVERIFY(object->property("regionRegistered").toBool());
    QTRY_VERIFY_WITH_TIMEOUT(object->property("ready").toBool(),3000);
    second["scale"]=1.1; object->setProperty("cels",QVariantList{first,second});
    QVERIFY(!object->property("regionRegistered").toBool());
  }
  void twentyDistinctScenesKeepRequiredReadingsInCamera() {
    QindaQt::Animation::registerTypes(); QQuickView view; QStringList warnings;
    connect(view.engine(),&QQmlEngine::warnings,this,[&](const QList<QQmlError> &errors) {
      for (const auto &error:errors) warnings.append(error.toString());
    });
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(1280,720);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml")));
    QVERIFY2(view.status()==QQuickView::Ready,qPrintable(warnings.join('\n'))); view.show();
    auto *root=view.rootObject(); QVERIFY(root);
    root->setProperty("telemetryReadings",readings()); root->setProperty("telemetryFresh",true);
    root->setProperty("displayReadings",QVariantMap{{"name","eDP-1"},{"width",1920},{"height",1080},
        {"refreshHertz",60.0},{"scale",1.25},{"bufferWidth",1600},{"bufferHeight",900},{"renderScale",1.25}});
    QFile file(QStringLiteral(CONFLUENCE_SOURCE "/city/scenes.json")); QVERIFY(file.open(QIODevice::ReadOnly));
    const auto scenes=QJsonDocument::fromJson(file.readAll()).array(); QCOMPARE(scenes.size(),20);
    auto *score=root->findChild<QindaQt::Animation::Score *>("director.score"); QVERIFY(score);
    QSet<QString> identities,images; double elapsed=0;
    QMap<QString,QList<double>> visits;
    QMap<QString,double> sceneDurations;
    for (const auto &value:score->document().value("shots").toArray()) {
      const auto cut=value.toObject(); const auto duration=cut.value("duration").toDouble();
      visits[cut.value("scene").toString()].append(elapsed+duration/2);
      sceneDurations[cut.value("scene").toString()]+=duration;
      elapsed+=duration;
    }
    auto *stage=root->findChild<QQuickItem *>("director.stage"); QVERIFY(stage);
    for (const auto &value:scenes) {
      const auto scene=value.toObject(); const auto id=scene.value("id").toString();
      identities.insert(id); images.insert(scene.value("image").toString());
      QVERIFY(visits.contains(id));
      for (const auto t:{visits[id].first(),visits[id].last()}) {
        root->setProperty("seconds",t); QCoreApplication::processEvents();
        QTRY_VERIFY2_WITH_TIMEOUT(root->property("assetsReady").toBool(),qPrintable(root->property("assetStatus").toString()),3000);
        QCOMPARE(root->property("sceneId").toString(),id); QVERIFY(root->property("telemetryEmbedded").toBool());
        auto *shot=visual(root,"scene."+id); QVERIFY(shot); QVERIFY(shot->opacity()>0.9);
        auto *console=visual(shot,"instrument.readings"); QVERIFY(console);
        QCOMPARE(map(console->property("readings")).value("cpuUsagePercent").toDouble(),23.0);
        const auto display=map(console->property("display")); QCOMPARE(display.value("width").toInt(),1920);
        QCOMPARE(display.value("bufferWidth").toInt(),1600); QVERIFY(console->property("fresh").toBool());
        bool world=false; for (auto *p=console->parentItem();p;p=p->parentItem()) if(p==stage) world=true;
        QVERIFY2(world,"Readings must share the painting's world/camera ancestor, never a window corner");
        for (const auto &corner:scene.value("corners").toArray()) {
          const auto q=corner.toArray(); const auto p=stage->mapToItem(root,QPointF(q[0].toDouble(),q[1].toDouble()));
          QVERIFY(p.x()>=-0.1 && p.x()<=root->width()+0.1 && p.y()>=-0.1 && p.y()<=root->height()+0.1);
        }
      }
    }
    QCOMPARE(identities.size(),20); QCOMPARE(images.size(),20); QCOMPARE(score->duration(),elapsed);
    // Portrait may letterbox the cinema image; it must never crop the live glass.
    for (const QSize size:{QSize(3440,1440),QSize(900,1440)}) {
      view.resize(size); QCoreApplication::processEvents(); QTRY_COMPARE(root->size(),QSizeF(size));
      root->setProperty("seconds",visits[QStringLiteral("06-flood-pumps")].first()); QCoreApplication::processEvents();
      QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
      const auto scene=scenes[5].toObject();
      for (const auto &corner:scene.value("corners").toArray()) {
        const auto q=corner.toArray(); const auto p=stage->mapToItem(root,QPointF(q[0].toDouble(),q[1].toDouble()));
        QVERIFY(p.x()>=-0.1 && p.x()<=root->width()+0.1 && p.y()>=-0.1 && p.y()<=root->height()+0.1);
      }
    }
    root->setProperty("configuration",QVariantMap{{"setting","Night kitchen"},{"cityActivity","quiet"},{"animatedRain",false},{"instrumentColor","Amber"}});
    root->setProperty("seconds",4.0); QCoreApplication::processEvents();
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000); QCOMPARE(score->duration(),sceneDurations[scenes[0].toObject().value("id").toString()]);
    QCOMPARE(root->property("sceneId").toString(),QString("01-night-kitchen"));
    auto *shot=visual(root,"scene.01-night-kitchen"); QVERIFY(shot);
    QCOMPARE(shot->property("activityScale").toDouble(),0.55); QVERIFY(!shot->property("raining").toBool());
    auto *console=visual(shot,"instrument.readings"); QVERIFY(console);
    QCOMPARE(console->property("phosphor").value<QColor>(),QColor("#d9b77c"));
    root->setProperty("telemetryFresh",false); QVERIFY(!console->property("fresh").toBool());
    root->setProperty("telemetryAgeMilliseconds",4500.0);
    for (const auto &style:QList<QPair<QString,QString>>{{"Service CRT","crt"},{"Trace","trace"},{"Meters","meters"},{"Dispatch","dispatch"},{"Status board","matrix"},{"Memory banks","banks"}}) {
      root->setProperty("configuration",QVariantMap{{"setting","Night kitchen"},{"instrumentDesign",style.first}});
      QCoreApplication::processEvents(); QTRY_VERIFY(root->property("assetsReady").toBool());
      auto *current=qobject_cast<QQuickItem *>(object(root->property("activeShot"))); QVERIFY(current);
      auto *surface=visual(current,"instrument.readings"); QVERIFY(surface);
      QCOMPARE(surface->property("instrumentStyle").toString(),style.second);
      QCOMPARE(surface->property("sampleAgeMilliseconds").toDouble(),4500.0);
    }
    root->setProperty("telemetryReadings",QVariantMap{});
    root->setProperty("configuration",QVariantMap{{"setting","Night kitchen"},{"instrumentDesign","Meters"}});
    QCoreApplication::processEvents(); QTRY_VERIFY(root->property("assetsReady").toBool());
    auto *current=qobject_cast<QQuickItem *>(object(root->property("activeShot"))); QVERIFY(current);
    auto *surface=visual(current,"instrument.readings"); QVERIFY(surface);
    auto *feed=surface->findChild<QObject *>("instrument.values"); QVERIFY(feed);
    const auto values=feed->property("main").value<QJSValue>().toVariant().toList(); QCOMPARE(values.size(),4);
    for (const auto &value:values) QCOMPARE(value.toMap().value("value").toString(),QString("—"));
    auto *needle=visual(surface,"instrument.needle"); QVERIFY(needle); QVERIFY(!needle->isVisible());
    root->setProperty("reducedMotion",true); QCOMPARE(root->property("stageSeconds").toDouble(),0.0);
    root->setProperty("reducedMotion",false); root->setProperty("configuration",QVariantMap{{"setting","All scenes"}});
    root->setProperty("seconds",0.0); QCoreApplication::processEvents();
    QTRY_VERIFY_WITH_TIMEOUT(root->property("assetsReady").toBool(),3000);
    // A failed future decode must not blank an already complete current picture.
    auto *next=qobject_cast<QQuickItem *>(object(root->property("nextShot"))); QVERIFY(next);
    next->setProperty("definition",QVariantMap{}); QCoreApplication::processEvents();
    QVERIFY(!root->property("prefetchReady").toBool()); QVERIFY(root->property("assetsReady").toBool());
    QVERIFY(root->property("telemetryEmbedded").toBool());
    QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
  }
};
QTEST_MAIN(MotionSceneTests)
#include "tst_motion_scene.moc"

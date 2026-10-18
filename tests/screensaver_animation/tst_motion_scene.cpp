// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/screensaver_animation/score.h>
#include <QFile>
#include <QJSEngine>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QtTest>
#include <cmath>

class MotionSceneTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void plantedStanceHasNoWorldSlide() {
    QFile file(QStringLiteral(CONFLUENCE_SOURCE "/animation/Motion.js")); QVERIFY(file.open(QIODevice::ReadOnly));
    auto text = QString::fromUtf8(file.readAll()); text.remove(QStringLiteral(".pragma library"));
    QJSEngine engine; QVERIFY(!engine.evaluate(text).isError());
    for (int side : {0,1}) {
      // Both feet: choose times strictly inside the planted interval, away
      // from heel/toe transitions. A body translation must cancel foot drift.
      const double start = side == 0 ? 0.1 : 0.68;
      double previous = 0;
      for (int i = 0; i < 8; ++i) {
        const double t = start + i * 0.02;
        const auto result = engine.evaluate(QStringLiteral("foot(%1,74,%2).x+74*%1").arg(t,0,'f',6).arg(side * 0.5));
        QVERIFY(!result.isError()); if (i) QVERIFY(std::abs(result.toNumber() - previous) < 0.0001);
        previous = result.toNumber();
      }
    }
  }
  void ikPreservesBonesAndReportsUnreachableTargets() {
    QFile file(QStringLiteral(CONFLUENCE_SOURCE "/animation/Motion.js")); QVERIFY(file.open(QIODevice::ReadOnly));
    auto text = QString::fromUtf8(file.readAll()); text.remove(QStringLiteral(".pragma library"));
    QJSEngine engine; QVERIFY(!engine.evaluate(text).isError());
    for (int bend : {-1,1}) for (const QPointF target : {QPointF(70,130),QPointF(-60,195),QPointF(0,0),QPointF(1000,1000)}) {
      const auto value = engine.evaluate(QStringLiteral("solve(point(0,0),point(%1,%2),130,120,%3)").arg(target.x()).arg(target.y()).arg(bend));
      QVERIFY(!value.isError());
      const auto joint = value.property("joint"), end = value.property("end");
      const QPointF j(joint.property("x").toNumber(),joint.property("y").toNumber());
      const QPointF e(end.property("x").toNumber(),end.property("y").toNumber());
      QVERIFY(std::abs(std::hypot(j.x(),j.y())-130) < 0.0001);
      QVERIFY(std::abs(std::hypot(e.x()-j.x(),e.y()-j.y())-120) < 0.0001);
      QVERIFY(std::isfinite(value.property("upper").toNumber()));
      if (target.x() == 1000) QVERIFY(value.property("error").toNumber() > 1000);
    }
  }
  void paintedSequenceKeepsContactsAndLoadsEveryCut() {
    QindaQt::Animation::registerTypes(); QQuickView view;
    QStringList warnings;
    connect(view.engine(), &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
      for (const auto &error : errors) warnings.push_back(error.toString());
    });
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(1280,720);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml")));
    QVERIFY2(view.status() == QQuickView::Ready, qPrintable(warnings.join('\n')));
    view.show(); QTest::qWait(250); auto *root = view.rootObject(); QVERIFY(root);
    const auto drawingsReady = [root] {
      int count=0;
      for (auto *item : root->findChildren<QQuickItem *>()) {
        if (!item->objectName().startsWith("walker.")) continue;
        ++count; if (!item->property("ready").toBool()) return false;
      }
      return count == 2;
    };
    QTRY_VERIFY_WITH_TIMEOUT(drawingsReady(),5000);
    QTRY_VERIFY2_WITH_TIMEOUT(root->property("assetsReady").toBool(),qPrintable(root->property("assetStatus").toString()),5000);
    int seen = 0;
    for (int frame = 0; frame < 20*24; ++frame) {
      root->setProperty("seconds", frame / 24.0); QCoreApplication::processEvents();
      int actors = 0;
      for (auto *item : root->findChildren<QQuickItem *>()) {
        if (!item->isVisible()) continue;
        if (item->objectName().startsWith("walker.")) {
          ++actors;
          QVERIFY(std::isfinite(item->property("plantedFoot").toDouble()));
          QVERIFY(item->property("ready").toBool());
          continue;
        }
        if (!item->objectName().startsWith("cast.")) continue;
        ++actors;
        const auto error = item->property("contactError").toDouble();
        QVERIFY2(std::isfinite(error) && error < 0.1,
            qPrintable(QStringLiteral("%1 at %2s exceeds arm reach by %3 rig units").arg(item->objectName()).arg(frame/24.0).arg(error)));
      }
      const bool environment = root->property("environmentView").toBool();
      QVERIFY2(environment ? actors == 0 : actors == 2,
          qPrintable(QStringLiteral("At %1s found %2 visible actors").arg(frame/24.0).arg(actors))); ++seen;
    }
    QCOMPARE(seen,480); QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
    auto *score = root->findChild<QindaQt::Animation::Score *>(QStringLiteral("director.score")); QVERIFY(score);
    QCOMPARE(score->duration(),20.0);
    root->setProperty("configuration",QVariantMap{{"setting","bridge"},{"weather","clear"},{"traffic","quiet"}});
    root->setProperty("seconds",0.0); QCoreApplication::processEvents();
    QCOMPARE(score->duration(),10.0); QVERIFY(root->property("bridge").toBool());
    QVERIFY(!root->property("rainy").toBool()); QVERIFY(!root->property("busy").toBool());
    root->setProperty("seconds",6.0); QVERIFY(root->property("environmentView").toBool());
    root->setProperty("configuration",QVariantMap{{"setting","market"},{"weather","rain"},{"traffic","busy"}});
    root->setProperty("seconds",0.0); QCoreApplication::processEvents();
    QCOMPARE(score->duration(),10.0); QVERIFY(!root->property("bridge").toBool());
    QVERIFY(root->property("rainy").toBool()); QVERIFY(root->property("busy").toBool());
    root->setProperty("seconds",3.0); root->setProperty("reducedMotion",true);
    QCOMPARE(root->property("stageSeconds").toDouble(),0.0);
    root->setProperty("reducedMotion",false);
    root->setProperty("configuration",QVariantMap{{"setting","cycle"}});
    auto *stage=root->findChild<QQuickItem *>(QStringLiteral("director.stage")); QVERIFY(stage);
    for (const QSize size : {QSize(1280,720),QSize(3440,1440),QSize(900,1440)}) {
      view.resize(size); QCoreApplication::processEvents();
      QTRY_COMPARE(root->size(),QSizeF(size));
      for (const int frame : {0,48,90,156,300,396,479}) {
        root->setProperty("seconds",frame/24.0); QCoreApplication::processEvents();
        QVERIFY(stage->x()<=0.01 && stage->y()<=0.01);
        QVERIFY(stage->x()+stage->width()*stage->scale()>=root->width()-0.01);
        QVERIFY(stage->y()+stage->height()*stage->scale()>=root->height()-0.01);
      }
    }
    QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
  }
  void heldWalkDrawingsPlantEachSupportingFoot() {
    QFile file(QStringLiteral(CONFLUENCE_SOURCE "/animation/CelData.js")); QVERIFY(file.open(QIODevice::ReadOnly));
    auto text = QString::fromUtf8(file.readAll()); text.remove(QStringLiteral(".pragma library"));
    QJSEngine engine;
    const auto data=engine.evaluate(text+QStringLiteral(";\n({walk:walk,renAdvance:renAdvance,renSupport:renSupport,commuterAdvance:commuterAdvance,commuterSupport:commuterSupport})"));
    QVERIFY2(!data.isError(),qPrintable(data.toString()));
    const auto walk=data.property(QStringLiteral("walk"));
    for (const auto &name : {QStringLiteral("ren"),QStringLiteral("commuter")}) {
      const int distance = name == QLatin1String("ren") ? 300 : 240;
      for (int cycle=0;cycle<3;++cycle) for (int half=0;half<2;++half) {
        double planted=0;
        for (int step=0;step<120;++step) {
          const double t=cycle+half*0.5+step/240.0;
          const auto pose=walk.call({QJSValue(t),QJSValue(1),data.property(name+QStringLiteral("Advance")),QJSValue(distance)});
          QVERIFY(!pose.isError());
          const int drawing=pose.property("drawing").toInt(); QVERIFY(drawing>=0 && drawing<8);
          const auto support=data.property(name+QStringLiteral("Support")).property(quint32(drawing)).toNumber();
          const double world=pose.property("x").toNumber()+support;
          if(step) QVERIFY(std::abs(world-planted)<0.0001);
          planted=world;
        }
      }
      const auto wrap=walk.call({QJSValue(1),QJSValue(1),data.property(name+QStringLiteral("Advance")),QJSValue(distance)});
      QCOMPARE(wrap.property("drawing").toInt(),0); QCOMPARE(wrap.property("x").toInt(),distance);
    }
  }
};
QTEST_MAIN(MotionSceneTests)
#include "tst_motion_scene.moc"

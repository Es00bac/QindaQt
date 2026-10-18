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
  void paintedMarketKeepsHandsWithinReach() {
    QindaQt::Animation::registerTypes(); QQuickView view;
    QStringList warnings;
    connect(view.engine(), &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
      for (const auto &error : errors) warnings.push_back(error.toString());
    });
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(1280,720);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/Scene.qml")));
    QVERIFY2(view.status() == QQuickView::Ready, qPrintable(warnings.join('\n')));
    view.show(); QTest::qWait(250); auto *root = view.rootObject(); QVERIFY(root);
    int seen = 0;
    for (int frame = 0; frame < 6*24; ++frame) {
      root->setProperty("seconds", frame / 24.0); QCoreApplication::processEvents();
      int actors = 0;
      for (auto *item : root->findChildren<QQuickItem *>()) {
        if (!item->objectName().startsWith("cast.") || !item->isVisible()) continue;
        ++actors;
        const auto error = item->property("contactError").toDouble();
        QVERIFY2(std::isfinite(error) && error < 0.1,
            qPrintable(QStringLiteral("%1 at %2s exceeds arm reach by %3 rig units").arg(item->objectName()).arg(frame/24.0).arg(error)));
      }
      QVERIFY2(actors >= 2 && actors <= 6,
          qPrintable(QStringLiteral("At %1s found %2 visible actors").arg(frame/24.0).arg(actors))); ++seen;
    }
    QCOMPARE(seen,144); QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
  }
};
QTEST_MAIN(MotionSceneTests)
#include "tst_motion_scene.moc"

// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_animation/score.h>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
#include <QQuickView>
#include <QtTest>

namespace {
QQuickItem *find(QQuickItem *root,const QString &name) {
  if (root->objectName()==name) return root;
  for (auto *child:root->childItems()) if (auto *item=find(child,name)) return item;
  return nullptr;
}
QVariantMap performance() {
  QFile file(QStringLiteral(CONFLUENCE_SOURCE "/city/scenes.json"));
  if (!file.open(QIODevice::ReadOnly)) return {};
  const auto scene=QJsonDocument::fromJson(file.readAll()).array().first().toObject();
  for (const auto &layout:scene["layouts"].toArray()) {
    const auto picture=layout.toObject();
    if (picture["id"].toString()=="acknowledgement")
      return picture["performances"].toArray().first().toObject().toVariantMap();
  }
  return {};
}
}
class CutoutFigureTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void jointsStayAttachedAndFacialChangesDoNotReplaceTheBody() {
    QindaQt::Animation::registerTypes(); QQuickView view;
    view.setSource(QUrl::fromLocalFile(QStringLiteral(CONFLUENCE_SOURCE "/city/DrawingPerformance.qml")));
    QCOMPARE(view.status(),QQuickView::Ready); auto *root=view.rootObject(); QVERIFY(root);
    const auto actor=performance(); QVERIFY(!actor.isEmpty());
    root->setProperty("performance",actor); view.show();
    QTRY_VERIFY_WITH_TIMEOUT(root->property("ready").toBool(),3000);
    auto *head=find(root,"joint.head"),*arm=find(root,"joint.forearm"),*wrist=find(root,"joint.wrist");
    auto *eyes=find(root,"patch.eyes"),*mouth=find(root,"patch.mouth");
    QVERIFY(head && arm && wrist && eyes && mouth);
    QCOMPARE(wrist->parentItem(),arm); QCOMPARE(eyes->parentItem(),head); QCOMPARE(mouth->parentItem(),head);
    const QPointF neck(591,322),elbow(521,640),hand(355,594);
    const auto neckAtRest=head->mapToItem(root,neck),elbowAtRest=arm->mapToItem(root,elbow);
    const auto faceAtRest=eyes->mapToItem(root,QPointF(515,180));
    root->setProperty("pose",QVariantMap{{"ack.head",4.0},{"ack.arm",-3.0},{"ack.wrist",2.0},{"ack.mouth",.9}});
    QCoreApplication::processEvents();
    QVERIFY(QLineF(head->mapToItem(root,neck),neckAtRest).length()<.001);
    QVERIFY(QLineF(arm->mapToItem(root,elbow),elbowAtRest).length()<.001);
    QVERIFY(QLineF(wrist->mapToItem(arm,hand),hand).length()<.001);
    QVERIFY(QLineF(eyes->mapToItem(root,QPointF(515,180)),faceAtRest).length()>1);
    QCOMPARE(eyes->mapToItem(head,QPointF(515,180)),QPointF(515,180));
    root->setProperty("seconds",26.0/24); QCoreApplication::processEvents();
    QCOMPARE(eyes->property("drawing").toInt(),2);
    QCOMPARE(find(root,"joint.head"),head);
    root->setProperty("reducedMotion",true); QCoreApplication::processEvents();
    QCOMPARE(eyes->property("drawing").toInt(),0);
    QVERIFY(QLineF(eyes->mapToItem(root,QPointF(515,180)),faceAtRest).length()<.001);
    QVERIFY(QLineF(wrist->mapToItem(arm,hand),hand).length()<.001);
  }
};
QTEST_MAIN(CutoutFigureTests)
#include "tst_cutout_figure.moc"

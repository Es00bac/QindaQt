// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_animation/scene_residency.h>
#include <QtTest>
using QindaQt::Animation::SceneResidency;
class SceneResidencyTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void entryAndReorderedCutReuseTheDecodedSuccessor() {
    SceneResidency p;
    p.request("A","C"); QCOMPARE(p.shownSlot(),-1); QVERIFY(!p.currentReady());
    p.available(0,"A",true); QCOMPARE(p.shownKey(),"A"); QVERIFY(p.currentReady());
    QCOMPARE(p.keys(),QStringList({"A","C"}));
    p.available(1,"C",true); p.request("C","B");
    QCOMPARE(p.shownSlot(),1); QCOMPARE(p.shownKey(),"C"); QVERIFY(p.currentReady());
    QCOMPARE(p.keys(),QStringList({"B","C"}));
  }
  void retainTheLastPictureWithoutEvictingItForPrefetch() {
    SceneResidency p; p.request("A","B"); p.available(0,"A",true);
    p.request("C","D"); QCOMPARE(p.shownKey(),"A"); QVERIFY(!p.currentReady());
    QCOMPARE(p.keys(),QStringList({"A","C"}));
    p.available(1,"B",true); QVERIFY(!p.currentReady());
    p.available(1,"C",true); QCOMPARE(p.shownKey(),"C"); QVERIFY(p.currentReady());
    QCOMPARE(p.keys(),QStringList({"D","C"}));
  }
  void crossCutAndOddCountWrapDoNotUseCatalogueParity() {
    SceneResidency p; p.request("A","B"); p.available(0,"A",true); p.available(1,"B",true);
    p.request("B","A"); QVERIFY(p.currentReady()); p.request("A","B"); QVERIFY(p.currentReady());
    for (int i=0;i<21;++i) {
      const auto current=QString::number(i),next=QString::number((i+1)%21);
      p.request(current,next); p.available(p.requestedSlot(),current,true);
      const int future=1-p.shownSlot(); p.available(future,next,true);
    }
    p.request("0","1"); QCOMPARE(p.shownKey(),"0"); QVERIFY(p.currentReady());
  }
  void aNewViewOfTheSamePlaceIsADifferentAsset() {
    SceneResidency p; p.request("kitchen/wide","kitchen/reverse"); p.available(0,"kitchen/wide",true);
    p.available(1,"kitchen/reverse",true); p.request("kitchen/reverse","kitchen/hands");
    QVERIFY(p.currentReady()); QCOMPARE(p.shownKey(),"kitchen/reverse");
    QCOMPARE(p.keys()[0],"kitchen/hands");
  }
  void noNextAssetNeedsNoSecondResident() {
    SceneResidency p; p.request("A",{}); p.available(0,"A",true);
    QVERIFY(p.currentReady()); QCOMPARE(p.keys()[1],QString{});
    QSignalSpy changed(&p,&SceneResidency::changed); p.request("A",{}); p.available(0,"A",true);
    QCOMPARE(changed.size(),0);
  }
};
QTEST_GUILESS_MAIN(SceneResidencyTests)
#include "tst_scene_residency.moc"

// SPDX-License-Identifier: LGPL-3.0-or-later
#include "saver_dismissal_p.h"
#include <QtTest>
using QindaQt::Screensaver::Detail::SaverDismissal;
using Input = SaverDismissal::Input;
class SaverDismissalTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void aSlowFirstFrameKeepsTheWholeGrace() {
    // The defect: launch-time grace had expired before a slow scene appeared.
    SaverDismissal policy;
    QVERIFY(!policy.dismisses(Input::Motion, -1, {10, 10}));
    QVERIFY(!policy.dismisses(Input::Press, -1));
    QVERIFY(!policy.dismisses(Input::Motion, 0, {40, 40}));
    QVERIFY(!policy.dismisses(Input::Press, SaverDismissal::GraceMilliseconds - 1));
    QVERIFY(policy.dismisses(Input::Press, SaverDismissal::GraceMilliseconds));
  }
  void keysDismissAtOnce() {
    SaverDismissal policy;
    QVERIFY(policy.dismisses(Input::Key, -1));
    QVERIFY(policy.dismisses(Input::Key, 5'000));
  }
  void motionNeedsRealTravelFromItsFirstPosition() {
    SaverDismissal policy;
    const qint64 armed = SaverDismissal::GraceMilliseconds + 1;
    // Motion inside the grace never becomes the anchor.
    QVERIFY(!policy.dismisses(Input::Motion, 10, {500, 500}));
    QVERIFY(!policy.dismisses(Input::Motion, armed, {100, 100}));
    QVERIFY(!policy.dismisses(Input::Motion, armed + 10, {104, 103}));
    QVERIFY(!policy.dismisses(Input::Motion, armed + 20, {100 + 12, 100}));
    QVERIFY(policy.dismisses(Input::Motion, armed + 30, {107, 106}));
  }
};
QTEST_GUILESS_MAIN(SaverDismissalTests)
#include "tst_saver_dismissal.moc"

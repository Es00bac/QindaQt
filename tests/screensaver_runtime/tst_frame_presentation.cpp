// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/frame_clock.h>
#include <QFile>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QtTest>
static void initializeSurface() { Q_INIT_RESOURCE(saver_surface); }
class FramePresentationTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void heldDrawingsKeepTimeAndHiddenSurfacesStopRequestingFrames() {
    initializeSurface(); QTemporaryDir directory; QVERIFY(directory.isValid());
    QFile file(directory.filePath("Held.qml")); QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("import QtQuick\nItem { objectName: \"held.scene\"; property real seconds: 0; property bool reducedMotion: false; Rectangle { anchors.fill: parent; color: \"#647374\" } }\n"); file.close();
    QindaQt::Screensaver::FrameClock clock; QQuickView view; QStringList warnings;
    connect(view.engine(),&QQmlEngine::warnings,this,[&](const QList<QQmlError> &errors) {
      for (const auto &e:errors) warnings.append(e.toString());
    });
    view.setResizeMode(QQuickView::SizeRootObjectToView); view.resize(640,360);
    view.setSource(QUrl("qrc:/qindaqt/savers/SaverSurface.qml")); QCOMPARE(view.status(),QQuickView::Ready);
    const QVariantMap environment{{"scene",QUrl::fromLocalFile(file.fileName())},{"title","HELD"},{"telemetryRequired",false},
        {"configuration",QVariantMap{{"values",QVariantMap{}},{"reducedMotion",false}}},
        {"clock",QVariant::fromValue<QObject *>(&clock)},
        {"telemetry",QVariantMap{{"readings",QVariantMap{}},{"fresh",false}}}};
    view.rootObject()->setProperty("environment",environment); view.show();
    QTRY_VERIFY_WITH_TIMEOUT(view.rootObject()->findChild<QQuickItem *>("held.scene"),2000);
    connect(&view,&QQuickWindow::frameSwapped,&clock,&QindaQt::Screensaver::FrameClock::framePresented);
    QSignalSpy advanced(&clock,&QindaQt::Screensaver::FrameClock::advanced);
    clock.configure(true,30); view.update();
    // No sensor, shader, GUI time label or continuously changing geometry is
    // available to accidentally keep the clock alive during a drawn hold.
    QTRY_VERIFY_WITH_TIMEOUT(advanced.size()>=5,600);
    QVERIFY(clock.seconds()>0.08);
    view.rootObject()->setVisible(false); QTest::qWait(100); advanced.clear();
    QTest::qWait(120); QVERIFY(advanced.size()<=1);
    clock.configure(false,30);
    QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
  }
};
QTEST_MAIN(FramePresentationTests)
#include "tst_frame_presentation.moc"

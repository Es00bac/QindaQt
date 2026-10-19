// SPDX-License-Identifier: LGPL-3.0-or-later
#include "studio_document.h"
#include "frame_strip_capture.h"
#include <QFile>
#include <QImage>
#include <QQmlContext>
#include <QQuickView>
#include <QTemporaryDir>
#include <QtTest>
class StudioCaptureTests : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void newMotionTracksHaveAnExplicitClockAndLaterKeysPreserveIt() {
    QTemporaryDir temp; QVERIFY(temp.isValid());
    QFile file(temp.filePath("score.json")); QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{\"schemaVersion\":1,\"cadence\":24,\"shots\":[{\"id\":\"held\",\"scene\":\"test\",\"duration\":2,\"tracks\":{}}]}"); file.close();
    StudioDocument document(file.fileName());
    QVERIFY(document.key("hand.y",12,"smooth","continuous"));
    QCOMPARE(document.trackClock("hand.y"),QString("continuous"));
    document.seek(.5); QVERIFY(document.key("hand.y",22,"out"));
    QCOMPARE(document.trackClock("hand.y"),QString("continuous"));
    const auto saved=document.text(); QVERIFY(!document.key("hand.y",40,"linear","network"));
    QCOMPARE(document.text(),saved); QVERIFY(document.key("hand.y",30,"linear","cel"));
    QCOMPARE(document.trackClock("hand.y"),QString("cel"));
  }
  void cleanPreviewKeepsHeldDrawingsAdvancingWithoutATimeLabel() {
    QTemporaryDir temp; QVERIFY(temp.isValid());
    QFile file(temp.filePath("score.json")); QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{\"schemaVersion\":1,\"cadence\":24,\"shots\":[{\"id\":\"held\",\"scene\":\"test\",\"duration\":2,\"tracks\":{}}]}"); file.close();
    StudioDocument document(file.fileName());
    QFile qml(temp.filePath("Held.qml")); QVERIFY(qml.open(QIODevice::WriteOnly));
    qml.write("import QtQuick\nRectangle { width: 64; height: 64; color: \"#213f40\" }\n"); qml.close();
    QQuickView view; view.setSource(QUrl::fromLocalFile(qml.fileName())); QCOMPARE(view.status(),QQuickView::Ready);
    document.attach(view); view.show(); document.setPlaying(true);
    QTRY_VERIFY_WITH_TIMEOUT(document.seconds()>0.15,600); document.setPlaying(false);
  }
  void refusesTheOldReadyPictureWhenReadinessChangesDuringSettle() {
    QTemporaryDir temp; QVERIFY(temp.isValid());
    QFile scoreFile(temp.filePath("score.json")); QVERIFY(scoreFile.open(QIODevice::WriteOnly));
    scoreFile.write("{\"schemaVersion\":1,\"cadence\":24,\"shots\":[{\"id\":\"a\",\"scene\":\"test\",\"duration\":1,\"tracks\":{}},{\"id\":\"b\",\"scene\":\"test\",\"duration\":1,\"tracks\":{}}]}");
    scoreFile.close(); StudioDocument document(scoreFile.fileName());
    QFile qml(temp.filePath("Frame.qml")); QVERIFY(qml.open(QIODevice::WriteOnly));
    qml.write("import QtQuick\nRectangle {\n"
        "id: frame; width: 64; height: 64; color: \"#ff0000\"\n"
        "property bool assetsReady: true\nproperty bool sceneFailed: false\n"
        "property string assetStatus: \"Delayed replacement picture\"\n"
        "property real sampleTime: doc.seconds\nonSampleTimeChanged: begin.restart()\n"
        "Timer { id: begin; interval: 25; onTriggered: { frame.assetsReady=false; decode.restart() } }\n"
        "Timer { id: decode; interval: 200; onTriggered: { frame.color=doc.score.shot.id===\"b\" ? \"#00ff00\" : \"#ff0000\"; frame.assetsReady=true } }\n}\n"); qml.close();
    QQuickView view; view.rootContext()->setContextProperty("doc",&document);
    view.setSource(QUrl::fromLocalFile(qml.fileName())); QCOMPARE(view.status(),QQuickView::Ready);
    view.show(); QVERIFY(view.rootObject());
    FrameStripCapture capture(document,*view.rootObject()); QSignalSpy done(&capture,&FrameStripCapture::finished);
    QString error; const auto output=temp.filePath("frames");
    QVERIFY2(capture.start(output,"0,24",&error),qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(done.size(),1,5000); QVERIFY(done[0][0].toBool());
    const QImage first(output+"/frame-00000.png"),second(output+"/frame-00024.png");
    QVERIFY(!first.isNull()); QVERIFY(!second.isNull());
    QCOMPARE(first.pixelColor(32,32),QColor("#ff0000"));
    QCOMPARE(second.pixelColor(32,32),QColor("#00ff00"));
  }
};
QTEST_MAIN(StudioCaptureTests)
#include "tst_studio_capture.moc"

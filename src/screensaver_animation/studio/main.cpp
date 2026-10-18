// SPDX-License-Identifier: GPL-3.0-or-later
#include "studio_document.h"
#include "frame_strip_capture.h"
#include "production_document.h"
#include <qindaqt/screensaver_runtime/saver_environment.h>
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickView>
#include <QQuickItem>
#include <QSGRendererInterface>
#include <QTimer>
#include <QQmlEngine>
#include <QFileInfo>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <algorithm>
#include <vector>
#include <memory>
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv); QQuickStyle::setStyle(QStringLiteral("Basic"));
  QCoreApplication::setApplicationName(QStringLiteral("QindaQt Saver Studio"));
  QCommandLineParser parser; parser.addHelpOption();
  parser.addOption({"package", "Local saver package to author", "directory"});
  parser.addOption({"quit-after", "QA exit in milliseconds", "milliseconds"});
  parser.addOption({"screenshot", "QA capture", "path"});
  parser.addOption({"at", "Start at sequence seconds", "seconds", "0"});
  parser.addOption({"score", "Score filename inside the local package", "filename", "score.json"});
  parser.addOption({"play", "Play the native animation immediately"});
  parser.addOption({"report", "Write native frame-interval evidence on exit", "path"});
  parser.addOption({"reference", "Local layout image for comparison", "path"});
  parser.addOption({"guides", "Include native pose/staging guides in offline review"});
  parser.addOption({"production", "Open the local drawing/exposure and registration panel"});
  parser.addOption({"filmstrip", "New directory for offline native frame grabs", "directory"});
  parser.addOption({"frames", "Comma-separated drawn frame numbers for review", "numbers", "0,12,24,36,48,60,72,84,96,108,120,143"});
  parser.process(app);
  const auto directory = QFileInfo(parser.value("package")).absoluteFilePath();
  const auto parent = QFileInfo(directory).dir().absolutePath();
  QindaQt::Session::DesktopControls::DesktopEntryScreensaverCatalog catalog({}, {parent}, [](const QString &) { return true; });
  const auto entry = catalog.entry(QFileInfo(directory).fileName());
  if (!entry || entry->qmlScene.isEmpty()) { qCritical("Local declarative package required"); return 2; }
  const auto scorePath = directory + '/' + parser.value("score");
  if (QFileInfo(scorePath).absolutePath() != directory) { qCritical("Score must be inside the package"); return 2; }
  StudioDocument document(scorePath);
  ProductionDocument artwork(directory,QStringLiteral(QINDAQT_NEON_BUILD_TOOL));
  if (!document.score()->property("valid").toBool()) {
    qCritical().noquote() << document.error(); return 2;
  }
  document.seek(parser.value("at").toDouble());
  QindaQt::Screensaver::SaverEnvironment environment; environment.setEntry(*entry);
  QQuickView view; view.setResizeMode(QQuickView::SizeRootObjectToView);
  bool qmlFailed = false;
  // AGENT-GUARD: a nested scene Loader can fail while Studio.qml itself is
  // Ready. Never export blank "successful" review frames for a broken scene.
  QObject::connect(view.engine(), &QQmlEngine::warnings, &app, [&](const QList<QQmlError> &) {
    qmlFailed = true;
    QTimer::singleShot(0, &app, [&app] { app.exit(3); });
  });
  environment.attach(view); document.attach(view);
  view.rootContext()->setContextProperty(QStringLiteral("studioDocument"), &document);
  view.rootContext()->setContextProperty(QStringLiteral("studioArtwork"), &artwork);
  view.rootContext()->setContextProperty(QStringLiteral("studioEnvironment"), &environment);
  view.rootContext()->setContextProperty(QStringLiteral("studioReference"), parser.isSet("reference")
      ? QUrl::fromLocalFile(QFileInfo(parser.value("reference")).absoluteFilePath()) : QUrl{});
  view.setSource(QUrl(QStringLiteral("qrc:/qindaqt/studio/Studio.qml")));
  if (view.status() == QQuickView::Error || qmlFailed) return 3;
  if (parser.isSet("guides")) view.rootObject()->setProperty("guides",true);
  if (parser.isSet("production")) view.rootObject()->setProperty("production",true);
  view.resize(1440, 1000); view.setTitle(QStringLiteral("Saver Studio · ") + entry->name); view.show();
  std::unique_ptr<FrameStripCapture> capture;
  bool captureFinished = false;
  if (parser.isSet("filmstrip")) {
    auto *frame = view.rootObject()->findChild<QQuickItem *>(QStringLiteral("animationFrame"));
    if (!frame) return 4;
    capture = std::make_unique<FrameStripCapture>(document,*frame);
    QObject::connect(capture.get(),&FrameStripCapture::finished,&app,[&](bool success) {
      captureFinished = true; app.exit(success ? 0 : 4);
    });
    QString error;
    if (!capture->start(parser.value("filmstrip"),parser.value("frames"),&error)) { qCritical().noquote() << error; return 4; }
  }
  QElapsedTimer frameTimer; frameTimer.start(); qint64 previous = 0;
  std::vector<double> intervals;
  QJsonArray stalls;
  QObject::connect(&view, &QQuickWindow::frameSwapped, &app, [&] {
    const auto now = frameTimer.nsecsElapsed();
    if (previous > 750000000) {
      const double ms = double(now-previous)/1000000.0;
      intervals.push_back(ms);
      if (ms > 33.5) stalls.append(QJsonObject{{"elapsedMilliseconds",double(now)/1000000.0},
        {"intervalMilliseconds",ms},{"sequenceSeconds",document.seconds()},
        {"telemetrySampleMilliseconds",environment.telemetry()->property("readings").toMap().value("sampleCostMicroseconds").toDouble()/1000.0}});
    }
    previous = now;
  });
  QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&] {
    if (!parser.isSet("report") || intervals.empty()) return;
    auto sorted = intervals; std::sort(sorted.begin(), sorted.end());
    double sum = 0; int longFrames = 0; for (double ms : intervals) { sum += ms; if (ms > 50) ++longFrames; }
    const QJsonObject report{{"samples", int(intervals.size())}, {"meanMilliseconds",sum / double(intervals.size())},
      {"p95Milliseconds",sorted[size_t(double(sorted.size() - 1) * 0.95)]}, {"maxMilliseconds",sorted.back()},
      {"intervalsOver50ms",longFrames}, {"warmupExcludedMilliseconds",750}, {"longIntervals",stalls},
      {"reviewCaptureEnabled",parser.isSet("screenshot") || parser.isSet("filmstrip")},
      {"renderer",view.rendererInterface()->graphicsApi() == QSGRendererInterface::Vulkan ? "Vulkan"
          : view.rendererInterface()->graphicsApi() == QSGRendererInterface::OpenGL ? "OpenGL"
          : view.rendererInterface()->graphicsApi() == QSGRendererInterface::Software ? "Software" : "Other"},
      {"scope",QStringLiteral("Qt frameSwapped intervals in the native authoring window; not physical scanout latency")}};
    QSaveFile output(parser.value("report"));
    if (output.open(QIODevice::WriteOnly)) { output.write(QJsonDocument(report).toJson()); output.commit(); }
  });
  if (parser.isSet("play") && !parser.isSet("filmstrip")) document.setPlaying(true);
  if (parser.isSet("screenshot")) QTimer::singleShot(2500, &app, [&] { view.grabWindow().save(parser.value("screenshot")); });
  if (parser.isSet("quit-after")) QTimer::singleShot(qBound(3000, parser.value("quit-after").toInt(), 60000), &app, &QCoreApplication::quit);
  const int result = app.exec();
  return capture && !captureFinished ? 4 : result;
}

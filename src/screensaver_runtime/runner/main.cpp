// SPDX-License-Identifier: GPL-3.0-or-later
#include "saver_dismissal_p.h"
#include <qindaqt/screensaver_runtime/saver_environment.h>
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <QCommandLineParser>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQuickView>
#include <QScreen>
#include <QTimer>
#include <memory>
#include <optional>
#include <vector>
using namespace QindaQt;
namespace {
// Event filter on every covering window; the decision is SaverDismissal's.
class DismissInput final : public QObject {
public:
  // GUI thread. The first call starts the grace; later calls change nothing.
  void framePresented() { if (!shown.isValid()) shown.start(); }
  bool eventFilter(QObject *, QEvent *event) override {
    using Input = Screensaver::Detail::SaverDismissal::Input;
    std::optional<Input> input;
    QPointF position;
    switch (event->type()) {
    case QEvent::KeyPress: input = Input::Key; break;
    case QEvent::MouseButtonPress: case QEvent::TouchBegin: case QEvent::Wheel:
      input = Input::Press; break;
    case QEvent::MouseMove:
      input = Input::Motion; position = static_cast<QMouseEvent *>(event)->globalPosition(); break;
    default: return false;
    }
    if (!policy.dismisses(*input, shown.isValid() ? shown.elapsed() : -1, position)) return false;
    QCoreApplication::quit(); return true;
  }
private:
  QElapsedTimer shown;
  Screensaver::Detail::SaverDismissal policy;
};
// A scene that never reports a presented frame still becomes dismissible by
// pointer after this long; keys work throughout.
constexpr int UnpresentedFallbackMilliseconds = 10'000;
}
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName(QStringLiteral("QindaQt Screensaver"));
  QCommandLineParser parser; parser.addHelpOption();
  parser.addOption({"saver", "Installed screensaver identifier", "id"});
  parser.addOption({"screensaver", "Cover all connected outputs; input dismisses"});
#if defined(QINDAQT_PRIVATE_SAVER_FIXTURE)
  // Never compiled into the installed runner or native lock executable.
  parser.addOption({"manifest-root", "Private fixture package directory", "directory"});
  parser.addOption({"quit-after", "Fixture duration in milliseconds", "milliseconds"});
  parser.addOption({"screenshot", "Save the private first output for visual QA", "path"});
#endif
  parser.process(app);
  Session::DesktopControls::DesktopEntryScreensaverCatalog catalog;
  std::optional<Session::DesktopControls::ScreensaverCatalogEntry> entry;
#if defined(QINDAQT_PRIVATE_SAVER_FIXTURE)
  if (parser.isSet("manifest-root")) {
    Session::DesktopControls::DesktopEntryScreensaverCatalog fixture({}, {parser.value("manifest-root")},
        [](const QString &) { return true; });
    entry = fixture.entry(parser.value("saver"));
  } else
#endif
  entry = catalog.entry(parser.value("saver"));
  if (!entry || entry->qmlScene.isEmpty()) { qCritical("No trusted screensaver with that identifier is installed"); return 2; }
  Screensaver::SaverEnvironment environment;
  environment.setEntry(*entry);
  std::vector<std::unique_ptr<QQuickView>> views;
  DismissInput dismiss;
  const bool allScreens = parser.isSet("screensaver");
  const auto addScreen = [&](QScreen *screen) {
    if (!screen || (!allScreens && !views.empty())) return;
    auto view = std::make_unique<QQuickView>();
    view->setScreen(screen); view->setColor(QColor("#080f1a"));
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    environment.attach(*view);
    view->rootContext()->setContextProperty(QStringLiteral("saverEnvironment"), &environment);
    view->setSource(QUrl(QStringLiteral("qrc:/qindaqt/savers/RunnerSurface.qml")));
    if (view->status() == QQuickView::Error) {
      for (const auto &error : view->errors()) qCritical().noquote() << error.toString();
      QTimer::singleShot(0, &app, [] { QCoreApplication::exit(3); }); return;
    }
    if (allScreens) {
      view->setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
      view->setCursor(Qt::BlankCursor); view->installEventFilter(&dismiss);
      // frameSwapped comes from the render thread; the queued, single-shot
      // connection runs framePresented on the GUI thread exactly once.
      QObject::connect(view.get(), &QQuickWindow::frameSwapped, &dismiss,
                       [&dismiss] { dismiss.framePresented(); },
                       static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
      view->setGeometry(screen->geometry()); view->showFullScreen();
    } else { view->resize(1280, 720); view->setTitle(entry->name); view->show(); }
    views.push_back(std::move(view));
  };
  if (allScreens) {
    QTimer::singleShot(UnpresentedFallbackMilliseconds, &dismiss, [&dismiss] { dismiss.framePresented(); });
    for (auto *screen : app.screens()) addScreen(screen);
  }
  else addScreen(app.primaryScreen());
  QObject::connect(&app, &QGuiApplication::screenAdded, &app, addScreen);
  QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [&](QScreen *screen) {
    std::erase_if(views, [screen](const auto &view) { return view->screen() == screen; });
  });
#if defined(QINDAQT_PRIVATE_SAVER_FIXTURE)
  if (parser.isSet("screenshot")) QTimer::singleShot(3500, &app, [&] {
    if (!views.empty() && !views.front()->grabWindow().save(parser.value("screenshot")))
      QCoreApplication::exit(4);
  });
  if (parser.isSet("quit-after")) QTimer::singleShot(qBound(4000, parser.value("quit-after").toInt(), 60000), &app, &QCoreApplication::quit);
#endif
  return app.exec();
}

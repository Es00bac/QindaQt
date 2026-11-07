// SPDX-License-Identifier: GPL-3.0-or-later
// Opt-in folder-open latency benchmark: prints how long each stage of opening
// a folder takes through the production model and Main.qml, offscreen.
// Usage: qindaqt_file_manager_folder_open_bench [extra folders...]
//        BENCH_TINY_LOOP=grid|list|columns ... (average open of a tiny folder)
// Run offscreen (QT_QPA_PLATFORM=offscreen); see docs/wiki/apps/file-manager.md.
#include "app_shell/file_manager_action_catalog.h"
#include "app_shell/file_manager_browsing_actions.h"
#include "fakes.h"
#include "model/applications_controller.h"
#include "model/clipboard_controller.h"
#include "model/column_listing.h"
#include "model/entry_facts.h"
#include "model/entry_properties.h"
#include "model/local_directory_lister.h"
#include "model/navigation_controller.h"
#include "model/places_controller.h"
#include "model/search_controller.h"
#include "mutation/local_mutation_backend.h"
#include "mutation/mutation_controller.h"
#include "model/entry_presentation.h"
#include "preview/local_preview.h"
#include "preview/preview_provider.h"
#include "preview/theme_icon_provider.h"
#include "window_fixtures.h"

#include "qindaqt/app_shell/application_coordinator.h"

#include <QClipboard>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>

using namespace QindaQt::Apps::FileManager;

namespace {

struct Window final {
  explicit Window(const QString &root, const QString &start)
      : navigation(std::make_unique<LocalDirectoryLister>(),
                   std::make_unique<Test::FakeFileLauncher>()),
        mutation(std::make_unique<LocalMutationBackend>(root + QStringLiteral("/Trash"))),
        clipboard(mutation, *QGuiApplication::clipboard()),
        places(std::make_unique<BookmarksStore>(root + QStringLiteral("/state"))),
        support(root), applications(QStringList{}),
        columnListing(std::make_unique<LocalDirectoryLister>()) {
    static_cast<void>(coordinator.replaceActions(fileManagerActionCatalog()));
    bindFileManagerBrowsingActions(coordinator, navigation);
    navigation.navigateTo(start);
    auto *previews = new PreviewProvider(std::make_unique<LocalPreviewDecoder>());
    auto *gallery = new PreviewProvider(
        std::make_unique<LocalPreviewDecoder>(LocalPreviewDecoder::galleryEdge));
    engine.addImageProvider(QStringLiteral("previews"), previews);
    engine.addImageProvider(QStringLiteral("gallery-previews"), gallery);
    engine.addImageProvider(QStringLiteral("theme-icons"), new ThemeIconProvider());
    QObject::connect(&navigation, &NavigationController::entriesChanged, &engine,
                     [this, previews, gallery] {
                       previews->setGeneration(navigation.listingGeneration());
                       gallery->setGeneration(navigation.listingGeneration());
                     });
    const auto object = [](QObject *value) { return QVariant::fromValue(value); };
    QVariantMap initial{{"navigationController", object(&navigation)},
                        {"mutationController", object(&mutation)},
                        {"clipboardController", object(&clipboard)},
                        {"propertiesController", object(&properties)},
                        {"searchController", object(&search)},
                        {"placesController", object(&places)},
                        {"applicationsController", object(&applications)},
                        {"entryFacts", object(&facts)},
                        {"columnListing", object(&columnListing)},
                        {"coordinator", object(&coordinator)}};
    support.insertInto(initial);
    engine.setInitialProperties(initial);
    engine.load(QUrl::fromLocalFile(QStringLiteral(QINDAQT_SOURCE_DIR) +
                                    QStringLiteral("/src/apps/file_manager/ui/Main.qml")));
    window = engine.rootObjects().isEmpty()
                 ? nullptr
                 : qobject_cast<QQuickWindow *>(engine.rootObjects().first());
  }
  ~Window() {
    const auto roots = engine.rootObjects();
    for (QObject *root : roots) {
      delete root;
    }
  }

  NavigationController navigation;
  MutationController mutation;
  ClipboardController clipboard;
  EntryPropertiesController properties;
  SearchController search;
  PlacesController places;
  Test::WindowSupportControllers support;
  ApplicationsController applications;
  EntryFacts facts;
  ColumnListing columnListing;
  QindaQt::AppShell::ApplicationCoordinator coordinator;
  QQmlApplicationEngine engine;
  QQuickWindow *window = nullptr;
};

void makeFolder(const QString &path, int count) {
  QDir().mkpath(path);
  const char *suffixes[] = {".txt", ".png", ".jpg", ".mp4", ".pdf", ".tar.gz", ".cpp", ""};
  for (int i = 0; i < count; ++i) {
    QFile file(QStringLiteral("%1/file-%2%3").arg(path).arg(i).arg(
        QString::fromLatin1(suffixes[i % 8])));
    if (file.open(QIODevice::WriteOnly)) {
      file.write("x");
    }
  }
  for (int i = 0; i < count / 20; ++i) {
    QDir().mkpath(QStringLiteral("%1/folder-%2").arg(path).arg(i));
  }
}

double ms(QElapsedTimer &timer) { return timer.nsecsElapsed() / 1e6; }

} // namespace

int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  QTemporaryDir temporary;
  const QString root = temporary.path();
  QStringList folders;
  for (int count : {300, 3000}) {
    const QString path = root + QStringLiteral("/n%1").arg(count);
    makeFolder(path, count);
    folders << path;
  }
  for (int i = 1; i < argc; ++i) {
    folders << QString::fromLocal8Bit(argv[i]);
  }

  std::printf("%-40s %7s %9s %9s %9s\n", "folder", "rows", "list", "navigate", "entries");
  for (const QString &folder : folders) {
    LocalDirectoryLister lister;
    QElapsedTimer t;
    t.start();
    const ListingResult listed = lister.list(folder);
    const double list = ms(t);
    NavigationController navigation(std::make_unique<LocalDirectoryLister>(),
                                    std::make_unique<Test::FakeFileLauncher>());
    t.restart();
    navigation.navigateTo(folder);
    while (navigation.property("listingPending").toBool()) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
    }
    const double navigate = ms(t);
    t.restart();
    const QVariantList entries = navigation.entries();
    const double marshal = ms(t);
    std::printf("%-40s %7lld %9.1f %9.1f %9.1f\n", qPrintable(folder.right(40)),
                static_cast<long long>(listed.entries.size()), list, navigate, marshal);
    double icon = 0, preview = 0, modified = 0, size = 0, kind = 0;
    for (const DirectoryEntry &entry : listed.entries) {
      t.restart(); static_cast<void>(entryIconName(entry)); icon += ms(t);
      t.restart(); static_cast<void>(previewUrl(entry, 1)); preview += ms(t);
      t.restart(); static_cast<void>(EntryPresentation::modifiedTextFor(entry)); modified += ms(t);
      t.restart(); static_cast<void>(EntryPresentation::sizeTextFor(entry)); size += ms(t);
      t.restart(); static_cast<void>(EntryPresentation::kindTextFor(entry)); kind += ms(t);
    }
    std::printf("    per-field ms: icon %.1f preview %.1f modified %.1f size %.1f kind %.1f\n",
                icon, preview, modified, size, kind);
  }

  if (qEnvironmentVariableIsSet("BENCH_TINY_LOOP")) {
    makeFolder(root + QStringLiteral("/tiny-a"), 3);
    makeFolder(root + QStringLiteral("/tiny-b"), 3);
    Window w(root, root);
    w.window->resize(1280, 800);
    w.window->show();
    static_cast<void>(QTest::qWaitForWindowExposed(w.window));
    w.navigation.setViewMode(qEnvironmentVariable("BENCH_TINY_LOOP"));
    QElapsedTimer t;
    t.start();
    constexpr int rounds = 60;
    for (int i = 0; i < rounds; ++i) {
      w.navigation.navigateTo(root + (i % 2 ? QStringLiteral("/tiny-a") : QStringLiteral("/tiny-b")));
      static_cast<void>(w.window->grabWindow());
    }
    std::printf("tiny folder open (navigate+frame), view %s: %.1f ms average\n",
                qPrintable(qEnvironmentVariable("BENCH_TINY_LOOP")), ms(t) / rounds);
    return 0;
  }
  for (const char *mode : {"grid", "details", "columns"}) {
    Window w(root, root);
    if (w.window == nullptr) {
      std::printf("window failed to load\n");
      return 1;
    }
    w.window->resize(1280, 800);
    w.window->show();
    static_cast<void>(QTest::qWaitForWindowExposed(w.window));
    w.navigation.setViewMode(QString::fromLatin1(mode));
    static_cast<void>(w.window->grabWindow());
    std::printf("\nMain.qml view=%s\n%-40s %9s %9s %9s %9s\n", mode, "folder", "blocked",
                "rows", "frame", "total");
    for (const QString &folder : folders) {
      for (int pass = 0; pass < 2; ++pass) {
        w.navigation.navigateTo(root);
        static_cast<void>(w.window->grabWindow());
        QCoreApplication::processEvents();
        QElapsedTimer t;
        t.start();
        w.navigation.navigateTo(folder);
        const double navigate = ms(t);
        while (w.navigation.property("listingPending").toBool()) {
          QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        }
        const double rows = ms(t);
        static_cast<void>(w.window->grabWindow());
        const double total = ms(t);
        std::printf("%-40s %9.1f %9.1f %9.1f %9.1f%s\n", qPrintable(folder.right(40)), navigate,
                    rows, total - rows, total, pass == 0 ? " (cold)" : "");
      }
    }
  }
  return 0;
}

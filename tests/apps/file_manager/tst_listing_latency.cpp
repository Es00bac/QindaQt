// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0451: a folder open never reads the disk or matches MIME globs on the
// GUI thread for a local folder, a slow read never blocks the window, a stale
// read never lands in a newer folder, and the listing is marshalled once per
// change. Work is counted, never timed, so the rows stay deterministic.
#include "fakes.h"
#include "model/column_listing.h"
#include "model/local_directory_lister.h"
#include "model/local_listing_worker.h"
#include "model/navigation_controller.h"
#include "preview/local_preview.h"

#include <QDir>
#include <QFile>
#include <QSemaphore>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <memory>

using namespace QindaQt::Apps::FileManager;

namespace {

[[nodiscard]] bool touch(const QString &path) {
  QFile file(path);
  return file.open(QIODevice::WriteOnly) && file.write("x") == 1;
}

// An off-thread lister whose reads of `slowPath` wait for release(); it
// records whether any read ran on the GUI thread.
class GatedLister final : public DirectoryLister {
public:
  explicit GatedLister(QString slowPath) : m_slowPath(std::move(slowPath)) {}

  [[nodiscard]] ListingResult list(const QString &absolutePath) const override {
    if (QThread::currentThread() == QCoreApplication::instance()->thread()) {
      m_guiThreadReads.fetch_add(1);
    }
    if (absolutePath == m_slowPath) {
      m_gate.acquire();
    }
    ListingResult result;
    result.path = absolutePath;
    DirectoryEntry entry;
    entry.name = QDir(absolutePath).dirName() + QStringLiteral(".txt");
    entry.absolutePath = absolutePath + QLatin1Char('/') + entry.name;
    result.entries = {entry};
    return result;
  }
  [[nodiscard]] bool listsOffThread(const QString &) const override { return true; }

  void release() const { m_gate.release(); }
  [[nodiscard]] int guiThreadReads() const { return m_guiThreadReads.load(); }

private:
  QString m_slowPath;
  mutable QSemaphore m_gate;
  mutable std::atomic_int m_guiThreadReads{0};
};

[[nodiscard]] QString firstName(const NavigationController &navigation) {
  const QVariantList entries = navigation.entries();
  return entries.isEmpty() ? QString()
                           : entries.constFirst().toMap().value(QStringLiteral("name")).toString();
}

} // namespace

class ListingLatencyTests final : public QObject {
  Q_OBJECT

private Q_SLOTS:
  void aQuickReadAnswersInTheSameCall();
  void aSlowReadShowsLoadingAndArrivesLater();
  void aSupersededReadNeverLands();
  void aRefreshKeepsTheRowsWhileItRereads();
  void theWorkerOutlivesNoReadItStarted();
  void aLocalFolderIsReadAndMatchedOffTheGuiThread();
  void theListingIsMarshalledOncePerChange();
  void columnsReuseAnUnchangedFolder();
  void columnsAnswerASlowFolderLater();
};

void ListingLatencyTests::aQuickReadAnswersInTheSameCall() {
  auto lister = std::make_shared<GatedLister>(QString());
  LocalListingWorker worker;
  QSignalSpy ready(&worker, &LocalListingWorker::listingReady);
  const auto result = worker.start(lister, 7, QStringLiteral("/quick"));
  QVERIFY(result.has_value());
  QCOMPARE(result->entries.size(), 1);
  QCOMPARE(lister->guiThreadReads(), 0);
  QCoreApplication::processEvents();
  QTest::qWait(20);
  QCOMPARE(ready.count(), 0); // claimed in the call: no second delivery
}

void ListingLatencyTests::aSlowReadShowsLoadingAndArrivesLater() {
  auto lister = std::make_unique<GatedLister>(QStringLiteral("/slow"));
  GatedLister *gate = lister.get();
  NavigationController navigation(std::move(lister),
                                  std::make_unique<Test::FakeFileLauncher>());
  QSignalSpy changed(&navigation, &NavigationController::entriesChanged);
  navigation.navigateTo(QStringLiteral("/slow"));
  QCOMPARE(navigation.currentPath(), QStringLiteral("/slow"));
  QVERIFY(navigation.listingPending());
  QCOMPARE(navigation.statusKey(), QStringLiteral("loading"));
  QCOMPARE(navigation.entryCount(), 0);
  gate->release();
  QTRY_VERIFY(!navigation.listingPending());
  QCOMPARE(firstName(navigation), QStringLiteral("slow.txt"));
  QCOMPARE(navigation.statusKey(), QStringLiteral("ready"));
  QCOMPARE(changed.count(), 2); // Loading, then the rows
  QCOMPARE(gate->guiThreadReads(), 0);
}

void ListingLatencyTests::aSupersededReadNeverLands() {
  auto lister = std::make_unique<GatedLister>(QStringLiteral("/slow"));
  GatedLister *gate = lister.get();
  NavigationController navigation(std::move(lister),
                                  std::make_unique<Test::FakeFileLauncher>());
  navigation.navigateTo(QStringLiteral("/slow"));
  QVERIFY(navigation.listingPending());
  navigation.navigateTo(QStringLiteral("/quick"));
  QVERIFY(!navigation.listingPending());
  QCOMPARE(firstName(navigation), QStringLiteral("quick.txt"));
  gate->release();
  QTest::qWait(100);
  QCOMPARE(navigation.currentPath(), QStringLiteral("/quick"));
  QCOMPARE(firstName(navigation), QStringLiteral("quick.txt"));
}

void ListingLatencyTests::aRefreshKeepsTheRowsWhileItRereads() {
  QTemporaryDir temporary;
  QVERIFY(temporary.isValid());
  QVERIFY(touch(temporary.filePath(QStringLiteral("kept.txt"))));
  // The gate only closes for the second read of the folder.
  class SecondReadGated final : public DirectoryLister {
  public:
    [[nodiscard]] ListingResult list(const QString &path) const override {
      if (m_reads.fetch_add(1) > 0) {
        gate.acquire();
      }
      return LocalDirectoryLister().list(path);
    }
    [[nodiscard]] bool listsOffThread(const QString &) const override { return true; }
    mutable QSemaphore gate;
    mutable std::atomic_int m_reads{0};
  };
  auto lister = std::make_unique<SecondReadGated>();
  SecondReadGated *gated = lister.get();
  NavigationController navigation(std::move(lister),
                                  std::make_unique<Test::FakeFileLauncher>());
  navigation.navigateTo(temporary.path());
  QCOMPARE(firstName(navigation), QStringLiteral("kept.txt"));
  navigation.refresh();
  QVERIFY(navigation.listingPending());
  QCOMPARE(firstName(navigation), QStringLiteral("kept.txt"));
  QCOMPARE(navigation.statusKey(), QStringLiteral("ready"));
  gated->gate.release();
  QTRY_VERIFY(!navigation.listingPending());
  QCOMPARE(firstName(navigation), QStringLiteral("kept.txt"));
}

void ListingLatencyTests::theWorkerOutlivesNoReadItStarted() {
  auto lister = std::make_shared<GatedLister>(QStringLiteral("/slow"));
  {
    LocalListingWorker worker;
    QVERIFY(!worker.start(lister, 1, QStringLiteral("/slow"), 0).has_value());
  } // destroyed while its read is blocked
  lister->release();
  QTRY_COMPARE(lister.use_count(), 1); // the job finished and let go
  QCoreApplication::processEvents();
}

void ListingLatencyTests::aLocalFolderIsReadAndMatchedOffTheGuiThread() {
  QTemporaryDir temporary;
  QVERIFY(temporary.isValid());
  // Extension-less, never-seen names: the slowest MIME glob case.
  const QString unique = QString::number(QDateTime::currentMSecsSinceEpoch());
  for (int i = 0; i < 400; ++i) {
    QVERIFY(touch(temporary.filePath(QStringLiteral("tool-%1-%2").arg(unique).arg(i))));
  }
  NavigationController navigation(std::make_unique<LocalDirectoryLister>(),
                                  std::make_unique<Test::FakeFileLauncher>());
  navigation.navigateTo(temporary.path());
  QTRY_VERIFY(!navigation.listingPending());
  QCOMPARE(navigation.offThreadListings(), quint64{1});
  QCOMPARE(navigation.entryCount(), 400);
  // Every name was matched by the worker; the GUI-thread marshal matches none.
  const quint64 before = entryIconNameMatchCount();
  const QVariantList rows = navigation.entries();
  QCOMPARE(rows.size(), 400);
  QCOMPARE(entryIconNameMatchCount(), before);
}

void ListingLatencyTests::theListingIsMarshalledOncePerChange() {
  QTemporaryDir temporary;
  QVERIFY(temporary.isValid());
  QVERIFY(touch(temporary.filePath(QStringLiteral("b.txt"))));
  QVERIFY(touch(temporary.filePath(QStringLiteral("a.txt"))));
  NavigationController navigation(std::make_unique<LocalDirectoryLister>(),
                                  std::make_unique<Test::FakeFileLauncher>());
  navigation.navigateTo(temporary.path());
  QTRY_VERIFY(!navigation.listingPending());
  const quint64 marshals = navigation.entriesMarshals();
  const QVariantList first = navigation.entries();
  const QVariantList second = navigation.entries();
  QCOMPARE(navigation.entriesMarshals(), marshals + 1);
  QVERIFY(first.constData() == second.constData()); // one shared list
  navigation.setSortColumn(QStringLiteral("name")); // reverses: a real change
  QCOMPARE(firstName(navigation), QStringLiteral("b.txt"));
  QCOMPARE(navigation.entriesMarshals(), marshals + 2);
}

void ListingLatencyTests::columnsReuseAnUnchangedFolder() {
  QTemporaryDir temporary;
  QVERIFY(temporary.isValid());
  QVERIFY(touch(temporary.filePath(QStringLiteral("one.txt"))));
  ColumnListing listing(std::make_unique<LocalDirectoryLister>());
  const auto names = [&listing, &temporary] {
    QStringList out;
    const QVariantList rows = listing.children(temporary.path(), false, QStringLiteral("name"),
                                               QStringLiteral("ascending"), true);
    for (const QVariant &row : rows) {
      out.append(row.toMap().value(QStringLiteral("name")).toString());
    }
    return out;
  };
  QCOMPARE(names(), QStringList{QStringLiteral("one.txt")});
  QCOMPARE(names(), QStringList{QStringLiteral("one.txt")});
  QCOMPARE(listing.reads(), quint64{1}); // the second ask was the cache
  QVERIFY(touch(temporary.filePath(QStringLiteral("two.txt"))));
  QCOMPARE(names(), (QStringList{QStringLiteral("one.txt"), QStringLiteral("two.txt")}));
  QCOMPARE(listing.reads(), quint64{2}); // the folder's stamp moved
}

void ListingLatencyTests::columnsAnswerASlowFolderLater() {
  auto lister = std::make_unique<GatedLister>(QStringLiteral("/"));
  GatedLister *gate = lister.get();
  ColumnListing listing(std::move(lister));
  QSignalSpy revision(&listing, &ColumnListing::revisionChanged);
  const auto ask = [&listing] {
    return listing.children(QStringLiteral("/"), false, QStringLiteral("name"),
                            QStringLiteral("ascending"), true);
  };
  QVERIFY(ask().isEmpty()); // still reading; the call did not block
  gate->release();
  QTRY_COMPARE(revision.count(), 1);
  QCOMPARE(ask().size(), 1);
  QCOMPARE(gate->guiThreadReads(), 0);
}

QTEST_GUILESS_MAIN(ListingLatencyTests)
#include "tst_listing_latency.moc"

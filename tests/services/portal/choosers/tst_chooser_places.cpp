// SPDX-License-Identifier: GPL-3.0-or-later
// Unit coverage for the file chooser's pure parts: history, GTK bookmark
// parsing, place building, location helpers and the preview pipeline.
#include "chooser_history.h"
#include "chooser_location.h"
#include "chooser_places.h"
#include "chooser_preview.h"
#include "chooser_preview_pane.h"
#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
class ChooserPlacesTests final : public QObject {
    Q_OBJECT
private:
    static void touch(const QString &path, const QByteArray &bytes = {}) {
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(bytes);
    }
    // Writes a spec-style thumbnail for `file` into <cache>/thumbnails/<dir>.
    static void writeThumb(const QString &cache, const QString &dir, const QString &file, const QString &mtime) {
        QImage image(32, 16, QImage::Format_RGB32); image.fill(Qt::red);
        image.setText(QStringLiteral("Thumb::MTime"), mtime);
        const auto path = ChooserPreview::thumbnailCachePath(cache, dir, file);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath())); QVERIFY(image.save(path, "PNG"));
    }
private Q_SLOTS:
    void historyRecordsBackAndForward() {
        ChooserHistory h; QVERIFY(!h.canGoBack() && !h.canGoForward());
        h.visit("/a"); h.visit("/b"); h.visit("/c"); h.visit("/c");
        QCOMPARE(h.size(), 3); QVERIFY(h.canGoBack() && !h.canGoForward());
        QCOMPARE(h.back(), QStringLiteral("/b")); QCOMPARE(h.back(), QStringLiteral("/a"));
        QVERIFY(h.back().isEmpty()); QVERIFY(h.canGoForward());
        QCOMPARE(h.forward(), QStringLiteral("/b")); QCOMPARE(h.current(), QStringLiteral("/b"));
    }
    void historyVisitDropsForwardEntries() {
        ChooserHistory h; h.visit("/a"); h.visit("/b"); h.back(); h.visit("/x");
        QVERIFY(!h.canGoForward()); QCOMPARE(h.back(), QStringLiteral("/a"));
    }
    void historyIsBoundedAndEvictsOldest() {
        ChooserHistory h;
        for (int i = 0; i < ChooserHistory::maximumEntries + 20; ++i) h.visit(QStringLiteral("/d%1").arg(i));
        QCOMPARE(h.size(), ChooserHistory::maximumEntries);
        int steps = 0; while (!h.back().isEmpty()) ++steps;
        QCOMPARE(steps, ChooserHistory::maximumEntries - 1); QCOMPARE(h.current(), QStringLiteral("/d20"));
    }
    void historyForgetKeepsCursorValid() {
        ChooserHistory h; h.visit("/a"); h.visit("/b"); h.visit("/c");
        h.back(); h.forget("/b");  // forgetting the current entry leaves the cursor on its successor
        QCOMPARE(h.current(), QStringLiteral("/c")); QVERIFY(!h.canGoForward());
        QCOMPARE(h.back(), QStringLiteral("/a")); QCOMPARE(h.forward(), QStringLiteral("/c"));
        h.forget("/c"); h.forget("/a"); QVERIFY(!h.canGoBack() && !h.canGoForward()); QVERIFY(h.current().isEmpty());
    }
    void gtkBookmarksParseFileUrisAndLabels() {
        const auto places = ChooserPlaces::parseGtkBookmarks(
            "file:///srv/data Data Files\n"
            "file:///home/u/My%20Docs\n"
            "\n"
            "sftp://host/path Remote\n"
            "smb://server/share\n"
            "file://remote/host/path\n"
            "file:relative\n"
            "http://example.org/x\n"
            "file:///tmp/%2e%2e/etc Dots\n");
        QCOMPARE(places.size(), 3);
        QCOMPARE(places[0].path, QStringLiteral("/srv/data")); QCOMPARE(places[0].label, QStringLiteral("Data Files"));
        QCOMPARE(places[1].path, QStringLiteral("/home/u/My Docs")); QCOMPARE(places[1].label, QStringLiteral("My Docs"));
        QCOMPARE(places[2].path, QStringLiteral("/etc"));  // cleaned, never relative
        QCOMPARE(places[0].kind, ChooserPlace::Kind::GtkBookmark);
    }
    void gtkBookmarksAreBounded() {
        QByteArray many; for (int i = 0; i < 1000; ++i) many += "file:///d" + QByteArray::number(i) + "\n";
        QVERIFY(ChooserPlaces::parseGtkBookmarks(many).size() <= 256);
    }
    void placesListStandardFoldersThenBookmarks() {
        QTemporaryDir home; QVERIFY(home.isValid());
        qputenv("HOME", home.path().toUtf8()); qputenv("XDG_CONFIG_HOME", home.filePath(".config").toUtf8());
        QVERIFY(QDir().mkpath(home.filePath("Documents"))); QVERIFY(QDir().mkpath(home.filePath("Downloads")));
        QVERIFY(QDir().mkpath(home.filePath("proj/a"))); QVERIFY(QDir().mkpath(home.filePath("proj/b")));
        QVERIFY(QDir().mkpath(home.filePath("state")));
        touch(home.filePath("state/bookmarks-v1.json"),
              QStringLiteral(R"({"version":1,"bookmarks":[{"name":"Alpha","path":"%1"}]})").arg(home.filePath("proj/a")).toUtf8());
        touch(home.filePath("gtk"),
              ("file://" + QUrl::toPercentEncoding(home.filePath("proj/a"), "/") + " Dup\n"
               "file://" + QUrl::toPercentEncoding(home.filePath("proj/b"), "/") + " Beta\n"
               "file://" + QUrl::toPercentEncoding(home.filePath("missing"), "/") + " Gone\n"));
        const auto places = ChooserPlaces::build(home.filePath("state"), home.filePath("gtk"));
        QStringList labels; for (const auto &p : places) labels << p.label;
        QCOMPARE(labels, (QStringList{"Home", "Documents", "Downloads", "File system", "Alpha", "Beta"}));
        QCOMPARE(places.last().kind, ChooserPlace::Kind::GtkBookmark);
        QCOMPARE(places[4].kind, ChooserPlace::Kind::FileManagerBookmark);
    }
    void locationResolveExpandsTildeAndRelative() {
        QCOMPARE(ChooserLocation::resolve("~", "/x", "/home/u"), QStringLiteral("/home/u"));
        QCOMPARE(ChooserLocation::resolve("~/a/../b", "/x", "/home/u"), QStringLiteral("/home/u/b"));
        QCOMPARE(ChooserLocation::resolve("sub/dir", "/x", "/home/u"), QStringLiteral("/x/sub/dir"));
        QCOMPARE(ChooserLocation::resolve("/etc//", "/x", "/home/u"), QStringLiteral("/etc"));
        QVERIFY(ChooserLocation::resolve("   ", "/x", "/h").isEmpty());
    }
    void folderNameValidationAndCreation() {
        for (const char *bad : {"", "  ", "a/b", ".", ".."}) QVERIFY2(!ChooserLocation::validateFolderName(bad).isEmpty(), bad);
        QVERIFY(!ChooserLocation::validateFolderName(QString(300, 'a')).isEmpty());
        QTemporaryDir dir; QString created;
        QVERIFY(ChooserLocation::createFolder(dir.path(), "new", &created).isEmpty());
        QVERIFY(QFileInfo(created).isDir());
        QVERIFY(!ChooserLocation::createFolder(dir.path(), "new", &created).isEmpty()); QVERIFY(created.isEmpty());
    }
    void thumbnailCachePathFollowsSpec() {
        const auto uri = QUrl::fromLocalFile("/home/u/My Pic.png").toString(QUrl::FullyEncoded).toUtf8();
        QCOMPARE(uri, QByteArray("file:///home/u/My%20Pic.png"));
        const auto md5 = QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex();
        QCOMPARE(ChooserPreview::thumbnailCachePath("/c", "large", "/home/u/My Pic.png"), QStringLiteral("/c/thumbnails/large/%1.png").arg(QString(md5)));
    }
    void sharedThumbnailRequiresMatchingMtime() {
        QTemporaryDir cache; const QString file = "/home/u/some video.mp4";
        writeThumb(cache.path(), "normal", file, "1000");
        QVERIFY(!ChooserPreview::readSharedThumbnail(cache.path(), file, 1000).isNull());
        QVERIFY(ChooserPreview::readSharedThumbnail(cache.path(), file, 1001).isNull());  // stale
        QVERIFY(ChooserPreview::readSharedThumbnail(cache.path(), "/other", 1000).isNull());
        writeThumb(cache.path(), "large", file, "1001");  // large is tried first but is stale-valid for 1001
        QVERIFY(!ChooserPreview::readSharedThumbnail(cache.path(), file, 1001).isNull());
    }
    void sharedThumbnailWithoutMtimeTextIsRejected() {
        QTemporaryDir cache; const QString file = "/x/y.mp4";
        QImage image(8, 8, QImage::Format_RGB32); image.fill(Qt::blue);
        const auto path = ChooserPreview::thumbnailCachePath(cache.path(), "large", file);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath())); QVERIFY(image.save(path, "PNG"));
        QVERIFY(ChooserPreview::readSharedThumbnail(cache.path(), file, 0).isNull());
    }
    void loadScalesImagesAndRefusesNonRegularFiles() {
        QTemporaryDir dir; QImage image(1000, 500, QImage::Format_RGB32); image.fill(Qt::green);
        QVERIFY(image.save(dir.filePath("big.png"), "PNG"));
        std::atomic_bool cancelled{false};
        const auto result = ChooserPreview::load(dir.filePath("big.png"), dir.filePath("nocache"), cancelled);
        QCOMPARE(result.kind, ChooserPreview::Kind::Image); QVERIFY(!result.image.isNull());
        QVERIFY(result.image.width() <= ChooserPreview::thumbnailEdge); QVERIFY(result.details.contains(QStringLiteral("1000×500")));
        QVERIFY(QFile::link(dir.filePath("big.png"), dir.filePath("link.png")));
        QCOMPARE(ChooserPreview::load(dir.filePath("link.png"), dir.path(), cancelled).kind, ChooserPreview::Kind::None);
        QCOMPARE(ChooserPreview::load(dir.path(), dir.path(), cancelled).kind, ChooserPreview::Kind::None);
        QCOMPARE(ChooserPreview::load("/dev/null", dir.path(), cancelled).kind, ChooserPreview::Kind::None);
        QCOMPARE(ChooserPreview::kindFor("a.mkv"), ChooserPreview::Kind::Video); QCOMPARE(ChooserPreview::kindFor("a.txt"), ChooserPreview::Kind::None);
        cancelled = true; QCOMPARE(ChooserPreview::load(dir.filePath("big.png"), dir.path(), cancelled).kind, ChooserPreview::Kind::None);
    }
    void videoWithoutToolFallsBackToCachedThumbnail() {
        QTemporaryDir dir, cache; touch(dir.filePath("clip.mp4"), "not really a video");
        const auto mtime = QFileInfo(dir.filePath("clip.mp4")).lastModified().toSecsSinceEpoch();
        writeThumb(cache.path(), "large", QFileInfo(dir.filePath("clip.mp4")).absoluteFilePath(), QString::number(mtime));
        std::atomic_bool cancelled{false};
        const auto result = ChooserPreview::load(QFileInfo(dir.filePath("clip.mp4")).absoluteFilePath(), cache.path(), cancelled);
        QCOMPARE(result.kind, ChooserPreview::Kind::Video); QVERIFY(!result.image.isNull());
    }
    void paneRejectsStaleResults() {
        ChooserPreviewPane pane; QTemporaryDir dir; QImage image(10, 10, QImage::Format_RGB32); image.fill(Qt::red);
        QVERIFY(image.save(dir.filePath("a.png"), "PNG"));
        pane.setCacheRoot(dir.path());
        pane.showFile(dir.filePath("a.png")); const auto first = pane.generation();
        pane.showFile(dir.filePath("a.png")); const auto second = pane.generation();
        QVERIFY(second != first);
        ChooserPreview::Result result; result.kind = ChooserPreview::Kind::Image; result.image = image; result.name = "late";
        QVERIFY(!pane.applyResult(first, result));
        QVERIFY(pane.applyResult(second, result));
        QVERIFY(pane.hasImage());
        pane.clear(); QVERIFY(!pane.applyResult(second, result));
    }
};
int main(int argc, char **argv) { QApplication app(argc, argv); ChooserPlacesTests tests; return QTest::qExec(&tests, argc, argv); }
#include "tst_chooser_places.moc"

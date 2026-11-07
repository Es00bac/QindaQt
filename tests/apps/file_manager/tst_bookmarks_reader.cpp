// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarks_reader.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace QindaQt::Apps::FileManager::Public;

class TestBookmarksReader final : public QObject {
  Q_OBJECT

private slots:
  void validInventoryIsRead();
  void missingFileIsEmpty();
  void oversizedFileIsRejected();
  void malformedJsonIsRejected();
  void nonAbsoluteOrUncleanPathsAreRejected_data();
  void nonAbsoluteOrUncleanPathsAreRejected();
  void unknownKeysAndWrongVersionAreRejected();
  void symlinkedStateRootIsRejected();
  void defaultDirectoryFollowsXdgState();

private:
  static bool write(const QString &dir, const QByteArray &bytes) {
    QFile file(QDir(dir).filePath(QStringLiteral("bookmarks-v1.json")));
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
  }
};

void TestBookmarksReader::validInventoryIsRead() {
  QTemporaryDir dir;
  QVERIFY(write(dir.path(),
                R"({"version":1,"bookmarks":[{"name":"Work","path":"/srv/work"},{"name":"Src","path":"/home/u/src"}]})"));
  const auto entries = readBookmarks(dir.path());
  QCOMPARE(entries.size(), 2);
  QCOMPARE(entries[0].name, QStringLiteral("Work"));
  QCOMPARE(entries[0].path, QStringLiteral("/srv/work"));
  QCOMPARE(entries[1].path, QStringLiteral("/home/u/src"));
}

void TestBookmarksReader::missingFileIsEmpty() {
  QTemporaryDir dir;
  QVERIFY(readBookmarks(dir.path()).isEmpty());
  QVERIFY(readBookmarks(dir.filePath(QStringLiteral("nonexistent"))).isEmpty());
}

void TestBookmarksReader::oversizedFileIsRejected() {
  QTemporaryDir dir;
  QByteArray big = R"({"version":1,"bookmarks":[],"pad":")";
  big.append(QByteArray(70 * 1024, 'x'));
  big.append("\"}");
  QVERIFY(write(dir.path(), big));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
}

void TestBookmarksReader::malformedJsonIsRejected() {
  QTemporaryDir dir;
  QVERIFY(write(dir.path(), "{not json"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
  QVERIFY(write(dir.path(), R"([1,2,3])"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
  QVERIFY(write(dir.path(), R"({"version":1,"bookmarks":[{"name":5,"path":"/x"}]})"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
}

void TestBookmarksReader::nonAbsoluteOrUncleanPathsAreRejected_data() {
  QTest::addColumn<QByteArray>("path");
  QTest::newRow("relative") << QByteArray("relative/dir");
  QTest::newRow("dotdot") << QByteArray("/a/../b");
  QTest::newRow("trailing slash") << QByteArray("/a/b/");
  QTest::newRow("empty") << QByteArray("");
}

void TestBookmarksReader::nonAbsoluteOrUncleanPathsAreRejected() {
  QFETCH(QByteArray, path);
  QTemporaryDir dir;
  // One bad entry rejects the whole inventory, exactly like the store.
  QVERIFY(write(dir.path(), R"({"version":1,"bookmarks":[{"name":"ok","path":"/ok"},{"name":"bad","path":")" + path + R"("}]})"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
}

void TestBookmarksReader::unknownKeysAndWrongVersionAreRejected() {
  QTemporaryDir dir;
  QVERIFY(write(dir.path(), R"({"version":2,"bookmarks":[]})"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
  QVERIFY(write(dir.path(), R"({"version":1,"bookmarks":[],"extra":true})"));
  QVERIFY(readBookmarks(dir.path()).isEmpty());
}

void TestBookmarksReader::symlinkedStateRootIsRejected() {
  QTemporaryDir dir;
  QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("real"))));
  QVERIFY(write(dir.filePath(QStringLiteral("real")), R"({"version":1,"bookmarks":[{"name":"A","path":"/a"}]})"));
  QVERIFY(QFile::link(dir.filePath(QStringLiteral("real")), dir.filePath(QStringLiteral("link"))));
  QCOMPARE(readBookmarks(dir.filePath(QStringLiteral("real"))).size(), 1);
  QVERIFY(readBookmarks(dir.filePath(QStringLiteral("link"))).isEmpty());
}

void TestBookmarksReader::defaultDirectoryFollowsXdgState() {
  qputenv("XDG_STATE_HOME", "/tmp/xdg-state-probe");
  QCOMPARE(bookmarksStateDirectory(), QStringLiteral("/tmp/xdg-state-probe/qindaqt-file-manager"));
}

QTEST_GUILESS_MAIN(TestBookmarksReader)
#include "tst_bookmarks_reader.moc"

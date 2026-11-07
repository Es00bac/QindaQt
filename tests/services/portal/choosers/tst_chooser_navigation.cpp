// SPDX-License-Identifier: GPL-3.0-or-later
// Widget journey for the file chooser's navigation bar, places, hidden toggle,
// New folder, typed locations and preview, against a temporary HOME.
#include "chooser_preview_pane.h"
#include "file_chooser_dialog.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeView>
using namespace QindaQt::Services::Portal;
class ChooserNavigationTests final : public QObject {
    Q_OBJECT
    QTemporaryDir m_home;
    QString p(const QString &relative) const { return QDir(QFileInfo(m_home.path()).canonicalFilePath()).filePath(relative); }
    static void touch(const QString &path) { QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath())); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("x"); }
    static QToolButton *button(QDialog &d, const char *name) { auto *b = d.findChild<QToolButton *>(name); [&] { QVERIFY(b); }(); return b; }
    static QString folder(QDialog &d) { return d.findChild<QLineEdit *>("portalFolder")->text(); }
    static QModelIndex rowNamed(QTreeView *view, const QString &name) {
        const auto *model = view->model();
        for (int r = 0; r < model->rowCount(view->rootIndex()); ++r) {
            const auto index = model->index(r, 0, view->rootIndex());
            if (index.data().toString() == name) return index;
        }
        return {};
    }
    FileChooserRequest request(const QString &start, FileChooserMode mode = FileChooserMode::Open) const {
        FileChooserRequest r; r.folder = start; r.mode = mode; return r;
    }
private Q_SLOTS:
    void initTestCase() {
        QVERIFY(m_home.isValid());
        qputenv("HOME", m_home.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", p(".config").toUtf8()); qputenv("XDG_CACHE_HOME", p(".cache").toUtf8());
        qputenv("XDG_STATE_HOME", p("state").toUtf8());
        for (const char *d : {"Documents", "Downloads", "proj/a", "proj/zdir", "proj/Bdir"}) QVERIFY(QDir().mkpath(p(d)));
        touch(p("proj/a/file.txt")); touch(p("proj/a/.hidden")); touch(p("proj/aaa.txt"));
        QImage image(64, 32, QImage::Format_RGB32); image.fill(Qt::red); QVERIFY(image.save(p("proj/a/pic.png"), "PNG"));
        touch(p("state/qindaqt-file-manager/bookmarks-v1.json"));
        QFile f(p("state/qindaqt-file-manager/bookmarks-v1.json")); QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(QStringLiteral(R"({"version":1,"bookmarks":[{"name":"Alpha","path":"%1"}]})").arg(p("proj/a")).toUtf8());
    }
    void upBackForwardHome() {
        FileChooserDialog dialog(request(p("proj/a"))); dialog.markReady();
        auto *back = button(dialog, "portalBack"), *forward = button(dialog, "portalForward"), *up = button(dialog, "portalUp"), *home = button(dialog, "portalHome");
        QCOMPARE(folder(dialog), p("proj/a")); QVERIFY(!back->isEnabled() && !forward->isEnabled() && up->isEnabled());
        up->click(); QCOMPARE(folder(dialog), p("proj")); QVERIFY(back->isEnabled());
        back->click(); QCOMPARE(folder(dialog), p("proj/a")); QVERIFY(forward->isEnabled() && !back->isEnabled());
        forward->click(); QCOMPARE(folder(dialog), p("proj"));
        home->click(); QCOMPARE(folder(dialog), p(""));
        QVERIFY(!home->toolTip().isEmpty() && !up->toolTip().isEmpty());
        auto *location = dialog.findChild<QLineEdit *>("portalFolder");
        location->setText("/"); QMetaObject::invokeMethod(location, "returnPressed", Qt::DirectConnection);
        QCOMPARE(folder(dialog), QStringLiteral("/")); QVERIFY(!up->isEnabled());
    }
    void placesSidebarNavigatesAndHighlights() {
        FileChooserDialog dialog(request(p("proj/a"))); dialog.markReady();
        auto *places = dialog.findChild<QListWidget *>("portalPlaces"); QVERIFY(places);
        QStringList labels; for (int i = 0; i < places->count(); ++i) labels << places->item(i)->text();
        QVERIFY(labels.contains("Home") && labels.contains("Documents") && labels.contains("Downloads") && labels.contains("File system"));
        QVERIFY(!labels.contains("Music")); QVERIFY(labels.contains("Bookmarks")); QVERIFY(labels.contains("Alpha"));
        QVERIFY(labels.indexOf("Alpha") > labels.indexOf("Bookmarks"));
        QCOMPARE(places->currentItem()->text(), QStringLiteral("Alpha"));  // current folder is highlighted
        const auto docs = places->findItems("Documents", Qt::MatchExactly).first();
        Q_EMIT places->itemClicked(docs);
        QCOMPARE(folder(dialog), p("Documents")); QCOMPARE(places->currentItem()->text(), QStringLiteral("Documents"));
        const auto header = places->findItems("Bookmarks", Qt::MatchExactly).first();
        Q_EMIT places->itemClicked(header); QCOMPARE(folder(dialog), p("Documents"));  // headers are inert
    }
    void hiddenToggleAndFoldersFirst() {
        FileChooserDialog dialog(request(p("proj/a"))); dialog.markReady();
        auto *view = dialog.findChild<QTreeView *>("portalFiles"); QVERIFY(view);
        QTRY_VERIFY(rowNamed(view, "file.txt").isValid());
        QVERIFY(!rowNamed(view, ".hidden").isValid());
        button(dialog, "portalShowHidden")->click();
        QTRY_VERIFY(rowNamed(view, ".hidden").isValid());
        button(dialog, "portalShowHidden")->click();
        QTRY_VERIFY(!rowNamed(view, ".hidden").isValid());
        button(dialog, "portalUp")->click();
        QTRY_VERIFY(rowNamed(view, "aaa.txt").isValid());
        const auto *model = view->model(); QVERIFY(model->rowCount(view->rootIndex()) >= 4);
        QStringList names; for (int r = 0; r < model->rowCount(view->rootIndex()); ++r) names << model->index(r, 0, view->rootIndex()).data().toString();
        QCOMPARE(names.mid(0, 3), (QStringList{"a", "Bdir", "zdir"}));  // folders first, natural case-insensitive order
        QCOMPARE(names.last(), QStringLiteral("aaa.txt"));
    }
    void typedFileSelectsItAndBadPathShowsError() {
        FileChooserDialog dialog(request(p("proj"))); dialog.markReady();
        auto *location = dialog.findChild<QLineEdit *>("portalFolder"); auto *error = dialog.findChild<QLabel *>("portalLocationError");
        auto *view = dialog.findChild<QTreeView *>("portalFiles"); auto *name = dialog.findChild<QLineEdit *>("portalFilename");
        location->setText(p("proj/a/file.txt")); QMetaObject::invokeMethod(location, "returnPressed", Qt::DirectConnection);
        QCOMPARE(folder(dialog), p("proj/a")); QCOMPARE(name->text(), QStringLiteral("file.txt"));
        QTRY_COMPARE(view->selectionModel()->selectedRows().size(), 1);
        QVERIFY(error->isHidden());
        location->setText(p("nope/missing")); QMetaObject::invokeMethod(location, "returnPressed", Qt::DirectConnection);
        QVERIFY(!error->isHidden()); QVERIFY(error->text().contains("does not exist")); QCOMPARE(folder(dialog), p("nope/missing"));
        QVERIFY(dialog.findChild<QToolButton *>("portalUp")->isEnabled());
        location->setText("~/Documents"); QMetaObject::invokeMethod(location, "returnPressed", Qt::DirectConnection);
        QCOMPARE(folder(dialog), p("Documents")); QVERIFY(error->isHidden());
    }
    void newFolderInSaveModeValidatesAndSelects() {
        FileChooserDialog open(request(p("proj"))); QVERIFY(!button(open, "portalNewFolder")->isVisibleTo(&open));
        FileChooserDialog dialog(request(p("proj"), FileChooserMode::Save)); dialog.markReady();
        QVERIFY(button(dialog, "portalNewFolder")->isVisibleTo(&dialog));
        auto *error = dialog.findChild<QLabel *>("portalLocationError"); auto *view = dialog.findChild<QTreeView *>("portalFiles");
        QVERIFY(!dialog.createFolderNamed("bad/name")); QVERIFY(!error->isHidden());
        QVERIFY(!dialog.createFolderNamed("a"));  // exists
        QVERIFY(dialog.createFolderNamed("made")); QVERIFY(QFileInfo(p("proj/made")).isDir()); QVERIFY(error->isHidden());
        QTRY_VERIFY(rowNamed(view, "made").isValid());
        QTRY_COMPARE(view->selectionModel()->selectedRows().size(), 1);
        QCOMPARE(view->selectionModel()->selectedRows().first().data().toString(), QStringLiteral("made"));
    }
    void acceptStillReturnsCanonicalUri() {
        FileChooserRequest r = request(p("proj/a")); FileChooserDialog dialog(r); dialog.markReady();
        dialog.findChild<QLineEdit *>("portalFilename")->setText("file.txt"); dialog.accept();
        QCOMPARE(dialog.response(), quint32(0));
        QCOMPARE(dialog.results().value("uris").toArray().first().toString(), QStringLiteral("file://") + p("proj/a/file.txt"));
        FileChooserDialog bad(request(p("proj/a"))); bad.markReady();
        bad.findChild<QLineEdit *>("portalFilename")->setText("../aaa.txt"); bad.accept(); QCOMPARE(bad.response(), quint32(1));
    }
    void previewShowsSelectedImage() {
        FileChooserDialog dialog(request(p("proj/a"))); dialog.markReady();
        auto *view = dialog.findChild<QTreeView *>("portalFiles"); auto *pane = dialog.findChild<ChooserPreviewPane *>("portalPreview"); QVERIFY(pane);
        QVERIFY(button(dialog, "portalShowPreview")->isChecked());
        QTRY_VERIFY(rowNamed(view, "pic.png").isValid());
        view->selectionModel()->select(rowNamed(view, "pic.png"), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        QTRY_VERIFY_WITH_TIMEOUT(pane->hasImage(), 5000);
        view->selectionModel()->select(rowNamed(view, "file.txt"), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        QVERIFY(!pane->hasImage());
        FileChooserDialog save(request(p("proj/a"), FileChooserMode::Save)); QVERIFY(!button(save, "portalShowPreview")->isChecked());
    }
};
QTEST_MAIN(ChooserNavigationTests)
#include "tst_chooser_navigation.moc"

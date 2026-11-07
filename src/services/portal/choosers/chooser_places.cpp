// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_places.h"
#include <bookmarks_reader.h>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
namespace ChooserPlaces {
namespace {
constexpr qint64 maximumGtkBytes = 64 * 1024;
constexpr int maximumGtkLines = 256;
struct Standard { QStandardPaths::StandardLocation location; const char *label; const char *icon; };
bool addIfNew(QList<ChooserPlace> &out, QSet<QString> &seen, ChooserPlace place) {
    const QFileInfo info(place.path); const auto canonical = info.canonicalFilePath();
    if (!info.isDir() || canonical.isEmpty() || seen.contains(canonical)) return false;
    place.path = canonical; seen.insert(canonical); out.append(std::move(place)); return true;
}
}
QList<ChooserPlace> parseGtkBookmarks(const QByteArray &contents) {
    QList<ChooserPlace> out;
    const auto lines = contents.left(maximumGtkBytes).split('\n');
    for (int i = 0; i < lines.size() && i < maximumGtkLines; ++i) {
        const auto line = QString::fromUtf8(lines.at(i)).trimmed();
        if (line.isEmpty()) continue;
        const auto space = line.indexOf(QLatin1Char(' '));
        const auto uri = space < 0 ? line : line.left(space);
        QString label = space < 0 ? QString{} : line.mid(space + 1).trimmed();
        const QUrl url(uri, QUrl::StrictMode);
        if (!url.isValid() || url.scheme() != QLatin1String("file") || !url.host().isEmpty()) continue;
        const auto path = QDir::cleanPath(url.path(QUrl::FullyDecoded));
        if (!QDir::isAbsolutePath(path) || path.contains(QChar::Null)) continue;
        if (label.isEmpty()) label = QFileInfo(path).fileName();
        if (label.isEmpty()) label = path;
        out.append({label.left(256), path, QStringLiteral("folder-bookmark"), ChooserPlace::Kind::GtkBookmark});
    }
    return out;
}
QString defaultFileManagerStateDirectory() { return QindaQt::Apps::FileManager::Public::bookmarksStateDirectory(); }
QString defaultGtkBookmarksFile() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)).filePath(QStringLiteral("gtk-3.0/bookmarks"));
}
QList<ChooserPlace> build(const QString &stateDirectory, const QString &gtkFile) {
    QList<ChooserPlace> out; QSet<QString> seen;
    const auto home = QFileInfo(QDir::homePath()).canonicalFilePath();
    addIfNew(out, seen, {QCoreApplication::translate("ChooserPlaces", "Home"), QDir::homePath(), QStringLiteral("user-home")});
    const Standard standard[] = {
        {QStandardPaths::DesktopLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Desktop"), "user-desktop"},
        {QStandardPaths::DocumentsLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Documents"), "folder-documents"},
        {QStandardPaths::DownloadLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Downloads"), "folder-download"},
        {QStandardPaths::MusicLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Music"), "folder-music"},
        {QStandardPaths::PicturesLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Pictures"), "folder-pictures"},
        {QStandardPaths::MoviesLocation, QT_TRANSLATE_NOOP("ChooserPlaces", "Videos"), "folder-videos"}};
    for (const auto &entry : standard) {
        const auto path = QStandardPaths::writableLocation(entry.location);
        if (path.isEmpty() || QFileInfo(path).canonicalFilePath() == home) continue;
        addIfNew(out, seen, {QCoreApplication::translate("ChooserPlaces", entry.label), path, QString::fromLatin1(entry.icon)});
    }
    addIfNew(out, seen, {QCoreApplication::translate("ChooserPlaces", "File system"), QStringLiteral("/"), QStringLiteral("drive-harddisk")});
    // AGENT-GUARD: the file manager's bookmarks are shown first and win on
    // duplicates; GTK entries are only a fallback for paths not yet listed.
    // Standard folders count as "seen" too so a bookmark of ~/Documents does
    // not appear twice in the sidebar.
    for (const auto &bookmark : QindaQt::Apps::FileManager::Public::readBookmarks(stateDirectory))
        addIfNew(out, seen, {bookmark.name, bookmark.path, QStringLiteral("folder-bookmark"), ChooserPlace::Kind::FileManagerBookmark});
    QFile file(gtkFile);
    if (QFileInfo(gtkFile).isFile() && file.open(QIODevice::ReadOnly))
        for (auto place : parseGtkBookmarks(file.read(maximumGtkBytes))) addIfNew(out, seen, std::move(place));
    return out;
}
}

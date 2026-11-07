// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QByteArray>
#include <QList>
#include <QString>
// One row of the chooser's places sidebar.
struct ChooserPlace {
    enum class Kind { Standard, FileManagerBookmark, GtkBookmark };
    QString label;
    QString path;      // canonical absolute directory
    QString iconName;  // freedesktop theme icon name
    Kind kind = Kind::Standard;
};
namespace ChooserPlaces {
// Parses the text of a GTK bookmarks file ("file:///path optional label" per
// line). Only file:// URIs with an absolute path are kept; everything else
// is ignored. Bounded: at most 256 lines are read from at most 64 KiB.
// Existence is NOT checked here (see build()).
QList<ChooserPlace> parseGtkBookmarks(const QByteArray &contents);
// Standard folders (Home, Desktop, ... File system), then File Manager
// bookmarks, then GTK bookmarks. Only existing directories are listed; the
// standard folders omit paths equal to Home; GTK bookmarks omit paths already
// shown. Reads $HOME-derived locations at call time. `fileManagerStateDirectory`
// and `gtkBookmarksFile` are injectable so tests need no real profile.
QList<ChooserPlace> build(const QString &fileManagerStateDirectory, const QString &gtkBookmarksFile);
QString defaultFileManagerStateDirectory();
QString defaultGtkBookmarksFile();
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QImage>
#include <QString>
#include <atomic>
// Worker-thread preview loading for the file chooser. No widgets, no GUI
// thread access: every function here is safe to run on a QThreadPool worker.
//
// AGENT-NOTE: File Manager has its own preview decoder, but it is a private
// seam bound to its DirectoryEntry identity model and has no freedesktop
// thumbnail cache or video support (ADR-0111). The chooser deliberately does
// not reach into it (module boundaries); the byte/pixel caps below mirror
// File Manager's LocalPreviewDecoder so both surfaces refuse the same inputs.
namespace ChooserPreview {
constexpr qint64 maximumImageBytes = 32 * 1024 * 1024;
constexpr qint64 maximumPixels = 40 * 1000 * 1000;
constexpr qint64 maximumThumbnailBytes = 4 * 1024 * 1024;
constexpr int thumbnailEdge = 256;
constexpr int videoTimeoutMilliseconds = 3000;
enum class Kind { None, Image, Video };
struct Result {
    Kind kind = Kind::None;
    QImage image;            // null when only an icon can be shown
    QString name, details;   // plain text, already formatted
};
// Extension-based kind; content is validated again when decoded.
Kind kindFor(const QString &path);
// freedesktop thumbnail spec: <cacheRoot>/thumbnails/<large|normal>/<md5(uri)>.png
QString thumbnailCachePath(const QString &cacheRoot, const QString &subdirectory, const QString &path);
// Returns the cached thumbnail only when its PNG text Thumb::MTime equals the
// file's current mtime (seconds), so an edited file never shows a stale one.
// Tries "large" then "normal". Null image when absent/invalid/oversized.
QImage readSharedThumbnail(const QString &cacheRoot, const QString &path, qint64 mtimeSeconds);
// Full pipeline. Refuses anything that is not a regular, non-symlink file
// (FIFOs, devices, directories) before opening it. Checks `cancelled` between
// steps and returns an empty Result once it is set. `ffmpegthumbnailer` is
// looked up on PATH and run with an argument list (no shell).
Result load(const QString &path, const QString &cacheRoot, const std::atomic_bool &cancelled);
}

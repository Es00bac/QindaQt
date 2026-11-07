// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_preview.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLocale>
#include <QMimeDatabase>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace ChooserPreview {
namespace {
// Opens without following links or blocking on a FIFO, then proves with fstat
// that the descriptor is a regular file. Returns the open QFile via `out`.
bool openRegular(const QString &path, QFile &out, struct stat *st) {
    const int fd = ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return false;
    if (::fstat(fd, st) != 0 || !S_ISREG(st->st_mode) || !out.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) { ::close(fd); return false; }
    return true;
}
QImage decodeScaled(QIODevice &device, QSize *originalSize, const std::atomic_bool &cancelled) {
    QImageReader reader(&device); reader.setAutoTransform(true);
    const auto format = reader.format().toLower();
    if (format.isEmpty() || format == "svg" || format == "svgz") return {};
    const QSize size = reader.size();
    if (!size.isValid() || qint64(size.width()) * size.height() > maximumPixels || cancelled) return {};
    if (originalSize) *originalSize = size;
    reader.setScaledSize(size.scaled(thumbnailEdge, thumbnailEdge, Qt::KeepAspectRatio));
    return cancelled ? QImage{} : reader.read();
}
QImage videoThumbnail(const QString &path, const std::atomic_bool &cancelled) {
    const auto tool = QStandardPaths::findExecutable(QStringLiteral("ffmpegthumbnailer"));
    if (tool.isEmpty() || cancelled) return {};
    QTemporaryDir dir; if (!dir.isValid()) return {};
    const auto output = dir.filePath(QStringLiteral("thumb.png"));
    QProcess process; process.setProgram(tool);
    process.setArguments({QStringLiteral("-i"), path, QStringLiteral("-o"), output, QStringLiteral("-s"), QString::number(thumbnailEdge), QStringLiteral("-t"), QStringLiteral("10%")});
    process.setStandardInputFile(QProcess::nullDevice());
    process.start();
    // Poll in short slices so a cancelled request stops the child promptly.
    for (int waited = 0; waited < videoTimeoutMilliseconds && process.state() != QProcess::NotRunning; waited += 50) {
        if (cancelled) break;
        process.waitForFinished(50);
    }
    if (process.state() != QProcess::NotRunning) { process.kill(); process.waitForFinished(500); return {}; }
    if (cancelled || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) return {};
    QFile file(output);
    if (!file.open(QIODevice::ReadOnly) || file.size() > maximumThumbnailBytes) return {};
    return decodeScaled(file, nullptr, cancelled);
}
}
Kind kindFor(const QString &path) {
    const auto name = QMimeDatabase().mimeTypeForFile(path, QMimeDatabase::MatchExtension).name();
    if (name.startsWith(QLatin1String("image/"))) return Kind::Image;
    if (name.startsWith(QLatin1String("video/"))) return Kind::Video;
    return Kind::None;
}
QString thumbnailCachePath(const QString &cacheRoot, const QString &subdirectory, const QString &path) {
    const auto uri = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded).toUtf8();
    const auto hash = QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex();
    return QDir(cacheRoot).filePath(QStringLiteral("thumbnails/%1/%2.png").arg(subdirectory, QString::fromLatin1(hash)));
}
QImage readSharedThumbnail(const QString &cacheRoot, const QString &path, qint64 mtimeSeconds) {
    for (const auto *subdirectory : {"large", "normal"}) {
        QFile file(thumbnailCachePath(cacheRoot, QString::fromLatin1(subdirectory), path));
        struct stat st{};
        if (!openRegular(file.fileName(), file, &st) || st.st_size > maximumThumbnailBytes) continue;
        QImageReader reader(&file);
        if (reader.format().toLower() != "png") continue;
        const QImage image = reader.read();
        if (image.isNull() || image.text(QStringLiteral("Thumb::MTime")).toLongLong() != mtimeSeconds
            || image.text(QStringLiteral("Thumb::MTime")).isEmpty()) continue;
        return image;
    }
    return {};
}
Result load(const QString &path, const QString &cacheRoot, const std::atomic_bool &cancelled) {
    Result result; const Kind kind = kindFor(path);
    if (kind == Kind::None || cancelled) return result;
    QFile file; struct stat st{};
    if (!openRegular(path, file, &st) || cancelled) return result;
    result.kind = kind; result.name = QFileInfo(path).fileName();
    result.details = QLocale().formattedDataSize(st.st_size);
    if (kind == Kind::Image) {
        if (st.st_size <= 0 || st.st_size > maximumImageBytes) return result;
        QSize size;
        result.image = readSharedThumbnail(cacheRoot, path, qint64(st.st_mtim.tv_sec));
        if (!result.image.isNull()) {
            size = QSize(result.image.text(QStringLiteral("Thumb::Image::Width")).toInt(), result.image.text(QStringLiteral("Thumb::Image::Height")).toInt());
        } else result.image = decodeScaled(file, &size, cancelled);
        if (size.isValid() && !size.isEmpty()) result.details += QStringLiteral(" · %1×%2").arg(size.width()).arg(size.height());
        if (cancelled) return {};
        return result;
    }
    file.close();
    result.image = readSharedThumbnail(cacheRoot, path, qint64(st.st_mtim.tv_sec));
    if (result.image.isNull()) result.image = videoThumbnail(path, cancelled);
    return cancelled ? Result{} : result;
}
}

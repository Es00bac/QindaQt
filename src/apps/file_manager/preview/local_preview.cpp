// SPDX-License-Identifier: GPL-3.0-or-later
#include "local_preview.h"
#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHash>
#include <QMimeDatabase>
#include <QMutex>
#include <QMutexLocker>
#include <algorithm>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace QindaQt::Apps::FileManager {
namespace {
bool matches(const struct stat &st, const DirectoryEntry &entry) {
  return S_ISREG(st.st_mode) &&
         static_cast<quint64>(st.st_dev) == entry.device &&
         static_cast<quint64>(st.st_ino) == entry.inode &&
         st.st_size == entry.identitySize &&
         static_cast<quint32>(st.st_mode) == entry.mode &&
         st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec ==
             entry.modifiedNanoseconds;
}
} // namespace
bool previewIdentityMatches(const DirectoryEntry &entry) {
  struct stat current{};
  return ::lstat(QFile::encodeName(entry.absolutePath).constData(), &current) ==
             0 &&
         matches(current, entry);
}
LocalPreviewDecoder::LocalPreviewDecoder(int maximumEdge)
    : m_maximumEdge(std::clamp(maximumEdge, 16, galleryEdge)) {}
QImage LocalPreviewDecoder::decode(const DirectoryEntry &entry,
                                   const std::atomic_bool &cancelled) const {
  if (cancelled || entry.isDirectory || entry.isSymlink ||
      entry.identitySize <= 0 || entry.identitySize > maximumBytes)
    return {};
  const int fd = ::open(QFile::encodeName(entry.absolutePath).constData(),
                        O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
  if (fd < 0)
    return {};
  QFile file;
  if (!file.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
    ::close(fd);
    return {};
  }
  struct stat before{};
  if (::fstat(fd, &before) != 0 || !matches(before, entry) || cancelled)
    return {};
  // Pin a bounded byte snapshot as well as the descriptor. A file that grows
  // while a codec reads must not evade the 32 MiB admission limit.
  QByteArray contents = file.read(entry.identitySize + 1);
  if (contents.size() != entry.identitySize || cancelled)
    return {};
  QBuffer bytes(&contents);
  if (!bytes.open(QIODevice::ReadOnly))
    return {};
  QImageReader reader(&bytes);
  // AGENT-GUARD: Only bounded raster decoders enter previews. SVG retains its
  // catalog icon; supported multi-frame raster files show their first frame; see ADR-0111 for the resource contract.
  const QByteArray format = reader.format().toLower();
  if (format != "png" && format != "jpeg" && format != "jpg" &&
      format != "bmp" && format != "webp")
    return {};
  const QSize dimensions = reader.size();
  if (!dimensions.isValid() ||
      static_cast<qint64>(dimensions.width()) * dimensions.height() >
          maximumPixels)
    return {};
  reader.setAutoTransform(true);
  reader.setScaledSize(dimensions.scaled(m_maximumEdge, m_maximumEdge, Qt::KeepAspectRatio));
  if (cancelled)
    return {};
  QImage result = reader.read();
  if (result.isNull())
    return {};
  struct stat after{}, pathNow{};
  if (cancelled || ::fstat(fd, &after) != 0 || !matches(after, entry) ||
      ::lstat(QFile::encodeName(entry.absolutePath).constData(), &pathNow) !=
          0 ||
      !matches(pathNow, entry))
    return {};
  return result.scaled(m_maximumEdge, m_maximumEdge, Qt::KeepAspectRatio,
                       Qt::SmoothTransformation);
}
namespace {
// ADR-0451: the icon of a non-folder row depends only on its name (MIME by
// extension, never by content), and the glob match costs up to ~0.1 ms per
// name. LocalListingWorker resolves a listing's names on its worker thread;
// the GUI-thread marshal then finds them here.
// AGENT-GUARD: shared by the GUI and worker threads; touch only under the
// mutex. The bound keeps a walk through huge folders from growing it forever.
constexpr qsizetype maximumMemoizedIconNames = 65536;
QMutex iconNameMutex;
QHash<QString, QString> iconNameMemo;
quint64 iconNameMatches = 0;
[[nodiscard]] QString iconNameForMime(const QString &name);
} // namespace
quint64 entryIconNameMatchCount() {
  const QMutexLocker lock(&iconNameMutex);
  return iconNameMatches;
}
QString entryIconName(const DirectoryEntry &entry) {
  // ADR-0262: an application row carries its own theme icon (never previewed:
  // it has no identity size, so previewUrl() below declines it).
  if (!entry.iconName.isEmpty())
    return entry.iconName;
  if (entry.isDirectory)
    return QStringLiteral("folder");
  {
    const QMutexLocker lock(&iconNameMutex);
    if (const auto found = iconNameMemo.constFind(entry.name); found != iconNameMemo.cend())
      return *found;
  }
  // Matched outside the lock: QMimeDatabase is thread-safe, and two threads
  // racing on one name only compute the same answer twice.
  const QString icon = iconNameForMime(entry.name);
  const QMutexLocker lock(&iconNameMutex);
  ++iconNameMatches;
  if (iconNameMemo.size() >= maximumMemoizedIconNames)
    iconNameMemo.clear();
  iconNameMemo.insert(entry.name, icon);
  return icon;
}
namespace {
QString iconNameForMime(const QString &name) {
  const auto mime = QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension);
  if (mime.name().startsWith(QLatin1String("image/")))
    return QStringLiteral("image-x-generic");
  if (mime.name().startsWith(QLatin1String("audio/")))
    return QStringLiteral("audio-x-generic");
  if (mime.name().startsWith(QLatin1String("video/")))
    return QStringLiteral("video-x-generic");
  if (mime.name().contains(QLatin1String("zip")) ||
      mime.name().contains(QLatin1String("tar")) ||
      mime.name().contains(QLatin1String("compressed")))
    return QStringLiteral("application-x-archive");
  if (mime.name() == QLatin1String("application/pdf"))
    return QStringLiteral("application-pdf");
  if (mime.name().contains(QLatin1String("script")) ||
      mime.name().contains(QLatin1String("src")) ||
      mime.name() == QLatin1String("application/json"))
    return QStringLiteral("text-x-script");
  if (mime.name().startsWith(QLatin1String("text/")))
    return QStringLiteral("text-x-generic");
  return QStringLiteral("application-octet-stream");
}
} // namespace
QString previewUrl(const DirectoryEntry &entry, quint64 generation) {
  if (entry.isDirectory || entry.isSymlink || entry.identitySize <= 0 ||
      entry.identitySize > LocalPreviewDecoder::maximumBytes ||
      entryIconName(entry) != QLatin1String("image-x-generic"))
    return {};
  const QJsonObject value{{"path", entry.absolutePath},
                          {"device", QString::number(entry.device)},
                          {"inode", QString::number(entry.inode)},
                          {"size", QString::number(entry.identitySize)},
                          {"mtime", QString::number(entry.modifiedNanoseconds)},
                          {"mode", QString::number(entry.mode)}};
  return QStringLiteral("image://previews/%1/%2")
      .arg(generation)
      .arg(QString::fromLatin1(QJsonDocument(value)
                                   .toJson(QJsonDocument::Compact)
                                   .toBase64(QByteArray::Base64UrlEncoding |
                                             QByteArray::OmitTrailingEquals)));
}
} // namespace QindaQt::Apps::FileManager

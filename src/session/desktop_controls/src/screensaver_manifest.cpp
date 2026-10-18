// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/session/desktop_controls/screensaver_manifest.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <cmath>
#include <sys/stat.h>
namespace QindaQt::Session::DesktopControls {
bool rootManagedScreensaverFile(const QString &path) {
  const QFileInfo file(path);
  QString current = file.canonicalFilePath();
  if (!file.isFile() || current.isEmpty()) return false;
  while (true) {
    struct stat st{};
    if (::stat(QFile::encodeName(current).constData(), &st) != 0 || st.st_uid != 0 || (st.st_mode & 0022)) return false;
    if (current == QLatin1String("/")) return true;
    current = QFileInfo(current).path();
  }
}
namespace {
bool safeId(const QString &id) {
  static const QRegularExpression grammar(QStringLiteral("^[a-z][a-z0-9-]{0,63}$"));
  return grammar.match(id).hasMatch() && id != QLatin1String("none") && id != QLatin1String("blank");
}
QUrl confinedFile(const QString &root, const QString &relative, const ScreensaverFileTrust &trusted) {
  if (relative.isEmpty() || QDir::isAbsolutePath(relative) || relative.contains(QLatin1Char('\\')) ||
      relative.split(QLatin1Char('/')).contains(QStringLiteral(".."))) return {};
  const auto path = QFileInfo(QDir(root).filePath(relative)).canonicalFilePath();
  const auto base = QFileInfo(root).canonicalFilePath();
  if (base.isEmpty() || !path.startsWith(base + QLatin1Char('/')) || !trusted || !trusted(path)) return {};
  return QUrl::fromLocalFile(path);
}
bool optionsValid(const QJsonArray &rows) {
  if (rows.size() > 24) return false;
  QSet<QString> seen;
  const QRegularExpression grammar(QStringLiteral("^[a-z][A-Za-z0-9]{0,47}$"));
  for (const auto &value : rows) {
    if (!value.isObject()) return false;
    const auto row = value.toObject(); const auto key = row.value("key").toString();
    if (!grammar.match(key).hasMatch() || seen.contains(key) || row.value("label").toString().isEmpty() ||
        row.value("label").toString().size() > 128) return false;
    seen.insert(key); const auto type = row.value("type").toString(); const auto def = row.value("default");
    if (type == QLatin1String("boolean")) { if (!def.isBool()) return false; }
    else if (type == QLatin1String("choice")) {
      const auto choices = row.value("choices").toArray();
      if (!def.isString() || choices.isEmpty() || choices.size() > 16 || !choices.contains(def)) return false;
      for (const auto &choice : choices) if (!choice.isString() || choice.toString().size() > 64) return false;
    } else if (type == QLatin1String("integer") || type == QLatin1String("number")) {
      if (!def.isDouble() || !row.value("minimum").isDouble() || !row.value("maximum").isDouble()) return false;
      const auto n = def.toDouble(), min = row.value("minimum").toDouble(), max = row.value("maximum").toDouble();
      if (!std::isfinite(n) || !std::isfinite(min) || !std::isfinite(max) || min < -10000 || max > 10000 ||
          min > n || n > max || (type == QLatin1String("integer") && (std::floor(n) != n || std::floor(min) != min || std::floor(max) != max))) return false;
    } else return false;
  }
  return true;
}
}
std::optional<ScreensaverCatalogEntry> loadScreensaverManifest(
    const QString &path, const ScreensaverFileTrust &trusted) {
  if (!trusted || !trusted(path)) return {};
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly) || file.size() > 65536) return {};
  const auto bytes = file.read(65537); if (bytes.size() > 65536) return {};
  QJsonParseError error{}; const auto json = QJsonDocument::fromJson(bytes, &error);
  if (error.error != QJsonParseError::NoError || !json.isObject()) return {};
  const auto object = json.object();
  const QSet<QString> allowed{"schemaVersion", "id", "name", "description", "icon", "scene", "lockScreen",
                              "telemetryRequired", "music", "configuration"};
  for (auto it = object.begin(); it != object.end(); ++it) if (!allowed.contains(it.key())) return {};
  if (object.value("schemaVersion") != QJsonValue(1) || !safeId(object.value("id").toString()) ||
      object.value("name").toString().isEmpty() || object.value("name").toString().size() > 128 ||
      object.value("description").toString().size() > 1024 ||
      !object.value("lockScreen").isBool() || !object.value("telemetryRequired").isBool()) return {};
  const auto root = QFileInfo(path).absolutePath();
  const auto scene = confinedFile(root, object.value("scene").toString(), trusted);
  if (scene.isEmpty() || !scene.toLocalFile().endsWith(QLatin1String(".qml"))) return {};
  if (object.contains("configuration") && !object.value("configuration").isArray()) return {};
  const auto rows = object.value("configuration").toArray(); if (!optionsValid(rows)) return {};
  ScreensaverCatalogEntry entry;
  entry.token = object.value("id").toString(); entry.name = object.value("name").toString();
  entry.comment = object.value("description").toString(); entry.iconName = object.value("icon").toString();
  entry.qmlScene = scene; entry.showsOnLockScreen = object.value("lockScreen").toBool();
  entry.telemetryRequired = object.value("telemetryRequired").toBool();
  entry.executable = QStringLiteral(QINDAQT_SCREENSAVER_EXECUTABLE);
  entry.arguments = {QStringLiteral("--saver"), entry.token, QStringLiteral("--screensaver")};
  entry.configuration = rows.toVariantList();
  if (object.contains("music")) {
    entry.music = confinedFile(root, object.value("music").toString(), trusted);
    if (entry.music.isEmpty()) return {};
  }
  return entry;
}
QList<ScreensaverCatalogEntry> discoverScreensaverManifests(
    const QStringList &roots, const ScreensaverFileTrust &trusted) {
  QList<ScreensaverCatalogEntry> entries; QSet<QString> seen;
  for (const auto &root : roots) {
    const auto names = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name).mid(0, 128);
    for (const auto &name : names) {
      if (!safeId(name) || seen.contains(name)) continue;
      const auto entry = loadScreensaverManifest(QDir(root).filePath(name + "/manifest.json"), trusted);
      if (!entry || entry->token != name) continue;
      entries.append(*entry); seen.insert(name);
    }
  }
  return entries;
}
QStringList systemScreensaverManifestDirectories() {
  auto roots = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
  roots.removeAll(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
  for (auto &root : roots) root = QDir(root).filePath(QStringLiteral("qindaqt/screensavers"));
  return roots;
}
}

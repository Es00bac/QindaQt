// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/apps/settings_appearance/theme_workbench.h>
#include <qindaqt/themes/theme_loader.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>
#include <cmath>
namespace QindaQt::Apps::SettingsAppearance {
namespace {
constexpr qint64 MaxBytes = 128 * 1024;
bool safeId(const QString &id) {
  static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9-]{0,63}$"));
  return pattern.match(id).hasMatch();
}
QByteArray bytes(const QJsonObject &document) { return QJsonDocument(document).toJson(QJsonDocument::Indented); }
}
ThemeWorkbench::ThemeWorkbench(QStringList directories, QString personalDirectory, QObject *parent)
    : QObject(parent), m_directories(std::move(directories)),
      m_personalDirectory(personalDirectory.isEmpty() ? QString{} : QDir(personalDirectory).absolutePath()) {}
QString ThemeWorkbench::name() const { return m_document.value(QStringLiteral("name")).toString(); }
QString ThemeWorkbench::themeId() const { return m_document.value(QStringLiteral("id")).toString(); }
QString ThemeWorkbench::json() const { return QString::fromUtf8(bytes(m_document)); }
bool ThemeWorkbench::fail(const QString &reason) { m_error = reason.left(512); Q_EMIT changed(); return false; }
bool ThemeWorkbench::accept(QJsonObject document) {
  if (m_ownedId.isEmpty() || document.value(QStringLiteral("id")).toString() != m_ownedId)
    return fail(tr("The personal theme identifier cannot be changed."));
  const auto title = document.value(QStringLiteral("name")).toString().trimmed();
  if (title.isEmpty() || title.size() > 80 || title.contains(QChar::Null))
    return fail(tr("Give the theme a name from 1 to 80 characters."));
  for (const auto ch : title) if (ch.unicode() < 0x20 || ch.unicode() == 0x7f)
    return fail(tr("Theme names cannot contain control characters."));
  document.insert(QStringLiteral("name"), title);
  const auto serialized = bytes(document);
  if (serialized.size() > MaxBytes) return fail(tr("Theme data exceeds 128 KiB."));
  const auto checked = Themes::ThemeLoader::fromJson(serialized, QStringLiteral("personal theme draft"));
  if (!checked.ok) return fail(checked.error);
  const bool rolesChanged = m_document.value(QStringLiteral("colors")).toObject().keys()
      != document.value(QStringLiteral("colors")).toObject().keys();
  m_document = std::move(document); m_error.clear();
  if (rolesChanged) Q_EMIT colorRolesChanged();
  Q_EMIT changed(); return true;
}
bool ThemeWorkbench::beginCopy(const QString &id) {
  if (!safeId(id)) return fail(tr("Choose an installed theme to copy."));
  for (const auto &directory : m_directories) {
    QFile file(QDir(directory).filePath(id + QStringLiteral(".json")));
    if (!file.exists()) continue;
    if (file.size() > MaxBytes || !file.open(QIODevice::ReadOnly)) return fail(tr("The source theme cannot be read."));
    const auto contents = file.read(MaxBytes + 1);
    const auto loaded = Themes::ThemeLoader::fromJson(contents, file.fileName());
    if (!loaded.ok || loaded.theme.id != id) return fail(loaded.ok ? tr("The source theme has a mismatched identifier.") : loaded.error);
    auto document = QJsonDocument::fromJson(contents).object();
    const auto previousId = m_ownedId;
    m_ownedId = QStringLiteral("personal-") + id.left(45) + QLatin1Char('-') + QUuid::createUuid().toString(QUuid::Id128).left(8);
    document.insert(QStringLiteral("schemaVersion"), 2);
    document.insert(QStringLiteral("id"), m_ownedId);
    document.insert(QStringLiteral("name"), tr("%1 · Personal").arg(loaded.theme.name).left(80));
    // A personal variant must not silently jump back to the original twin
    // when its author edits colors. Appearance still offers explicit schemes.
    document.remove(QStringLiteral("variants"));
    if (!accept(std::move(document))) { m_ownedId = previousId; return false; }
    m_savedPath.clear(); Q_EMIT changed(); return true;
  }
  return fail(tr("The selected source theme is no longer installed."));
}
bool ThemeWorkbench::setName(const QString &title) {
  auto next = m_document; next.insert(QStringLiteral("name"), title); return accept(std::move(next));
}
QStringList ThemeWorkbench::colorRoles() const { return m_document.value(QStringLiteral("colors")).toObject().keys(); }
QVariantList ThemeWorkbench::colors() const {
  QVariantList result; const auto values = m_document.value(QStringLiteral("colors")).toObject();
  for (auto it = values.begin(); it != values.end(); ++it)
    result << QVariantMap{{QStringLiteral("role"), it.key()}, {QStringLiteral("value"), it.value().toString()}};
  return result;
}
bool ThemeWorkbench::setColor(const QString &role, const QString &value) {
  auto values = m_document.value(QStringLiteral("colors")).toObject();
  const QColor color(value);
  if (!values.contains(role) || !color.isValid()) return fail(tr("Choose a valid color for a listed palette role."));
  values.insert(role, color.name(color.alpha() == 255 ? QColor::HexRgb : QColor::HexArgb));
  auto next = m_document; next.insert(QStringLiteral("colors"), values); return accept(std::move(next));
}
QVariantList ThemeWorkbench::surfaces() const {
  const auto loaded = Themes::ThemeLoader::fromJson(bytes(m_document), QStringLiteral("personal theme draft"));
  QVariantList result; if (!loaded.ok) return result;
  for (const auto &surface : Themes::SurfaceNames::all()) {
    auto row = loaded.theme.surface(surface).toVariantMap();
    row.insert(QStringLiteral("surface"), surface); row.insert(QStringLiteral("radius"), loaded.theme.surfaceRadius(surface));
    result << row;
  }
  return result;
}
bool ThemeWorkbench::setSurface(const QString &surface, const QString &field, const QVariant &value) {
  if (!Themes::SurfaceNames::all().contains(surface)) return fail(tr("Unknown theme surface."));
  if (field == QStringLiteral("blur") || field == QStringLiteral("highlight")) {
    if (value.metaType() != QMetaType::fromType<bool>()) return fail(tr("This material choice must be on or off."));
  } else if (field == QStringLiteral("opacity") || field == QStringLiteral("border") || field == QStringLiteral("shadow")) {
    if (value.metaType().id() != QMetaType::Double && value.metaType().id() != QMetaType::Int)
      return fail(tr("This material choice must be a number."));
    if (!std::isfinite(value.toDouble())) return fail(tr("Material values must be finite."));
  } else if (field != QStringLiteral("tint")) return fail(tr("Unknown material choice."));
  auto all = m_document.value(QStringLiteral("surfaces")).toObject(); auto entry = all.value(surface).toObject();
  entry.insert(field, QJsonValue::fromVariant(value)); all.insert(surface, entry);
  auto next = m_document; next.insert(QStringLiteral("surfaces"), all); return accept(std::move(next));
}
bool ThemeWorkbench::setRadius(const QString &surface, int radius) {
  if (!Themes::SurfaceNames::all().contains(surface) || radius < 0 || radius > 32) return fail(tr("Surface corners range from 0 to 32."));
  auto values = m_document.value(QStringLiteral("radii")).toObject(); values.insert(surface, radius);
  auto next = m_document; next.insert(QStringLiteral("radii"), values); return accept(std::move(next));
}
QVariantList ThemeWorkbench::motions() const {
  const auto loaded = Themes::ThemeLoader::fromJson(bytes(m_document), QStringLiteral("personal theme draft"));
  QVariantList result; if (!loaded.ok) return result;
  for (const auto &motion : Themes::MotionNames::all()) {
    auto row = loaded.theme.motion(motion).toVariantMap(); row.insert(QStringLiteral("motion"), motion); result << row;
  }
  return result;
}
bool ThemeWorkbench::setMotion(const QString &motion, int duration, const QString &easing) {
  if (!Themes::MotionNames::all().contains(motion) || duration < 0 || duration > 1000 || !Themes::MotionNames::easings().contains(easing))
    return fail(tr("Choose a known motion and easing, with a duration from 0 to 1000 ms."));
  auto values = m_document.value(QStringLiteral("motion")).toObject();
  values.insert(motion, QJsonObject{{QStringLiteral("duration"), duration}, {QStringLiteral("easing"), easing}});
  auto next = m_document; next.insert(QStringLiteral("motion"), values); return accept(std::move(next));
}
bool ThemeWorkbench::setJson(const QString &text) {
  const auto contents = text.toUtf8();
  if (contents.size() > MaxBytes) return fail(tr("Theme data exceeds 128 KiB."));
  const auto document = QJsonDocument::fromJson(contents);
  if (!document.isObject()) return fail(tr("Theme data must be a JSON object."));
  return accept(document.object());
}
bool ThemeWorkbench::save() {
  if (m_personalDirectory.isEmpty()) return fail(tr("The personal themes folder is unavailable."));
  if (!active() || !safeId(m_ownedId) || themeId() != m_ownedId || !m_ownedId.startsWith(QStringLiteral("personal-"))) return fail(tr("Create a personal copy before saving."));
  const auto serialized = bytes(m_document);
  const auto checked = Themes::ThemeLoader::fromJson(serialized, QStringLiteral("personal theme save"));
  if (!checked.ok || serialized.size() > MaxBytes) return fail(checked.ok ? tr("Theme data exceeds 128 KiB.") : checked.error);
  if (!QDir().mkpath(m_personalDirectory)) return fail(tr("The personal themes folder cannot be created."));
  const auto target = QDir(m_personalDirectory).filePath(m_ownedId + QStringLiteral(".json"));
  if (QFileInfo(target).isSymLink()) return fail(tr("A personal theme cannot replace a symbolic link."));
  QSaveFile output(target); output.setDirectWriteFallback(false);
  if (!output.open(QIODevice::WriteOnly) || output.write(serialized) != serialized.size() || !output.commit())
    return fail(tr("The personal theme could not be saved atomically."));
  const auto readback = Themes::ThemeLoader::fromFile(target);
  if (!readback.ok || readback.theme.toVariantMap() != checked.theme.toVariantMap()) return fail(tr("The saved theme could not be verified."));
  m_savedPath = target; m_error.clear(); Q_EMIT changed(); Q_EMIT saved(m_ownedId); return true;
}
}

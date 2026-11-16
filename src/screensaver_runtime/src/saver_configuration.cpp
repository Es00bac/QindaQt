// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/saver_configuration.h>
#include <qindaqt/services/settings_client/confirmed_value_writer.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cmath>
namespace QindaQt::Screensaver {
using namespace Services::SettingsClient;
namespace {
constexpr auto OptionsKey = "power.screensaverOptions";
bool accepted(const QVariantMap &row, const QVariant &value) {
  const auto type = row.value("type").toString();
  if (type == QLatin1String("boolean")) return value.metaType().id() == QMetaType::Bool;
  if (type == QLatin1String("choice"))
    return value.metaType().id() == QMetaType::QString && row.value("choices").toList().contains(value);
  if (value.metaType().id() != QMetaType::Double && value.metaType().id() != QMetaType::Int &&
      value.metaType().id() != QMetaType::LongLong) return false;
  const auto n = value.toDouble();
  return std::isfinite(n) && n >= row.value("minimum").toDouble() && n <= row.value("maximum").toDouble() &&
      (type != QLatin1String("integer") || std::floor(n) == n);
}
}
class SaverConfiguration::Private {
public:
  Private(SettingsClient &s, bool edit) : settings(s), writer(s), editor(edit) {}
  SettingsClient &settings;
  ConfirmedValueWriter writer;
  Session::DesktopControls::ScreensaverCatalogEntry entry;
  QJsonObject document;
  QVariantMap values;
  QString error;
  bool editor = false, available = false, reducedMotion = true, reducedTransparency = true;
  double textGrowth = 1.0;
};
QStringList SaverConfiguration::scopedKeys() {
  return {QString::fromLatin1(OptionsKey), QStringLiteral("accessibility.reducedMotion"),
          QStringLiteral("accessibility.reducedTransparency"),
          QStringLiteral("fonts.pointSize"), QStringLiteral("accessibility.textScale")};
}
SaverConfiguration::SaverConfiguration(SettingsClient &settings, bool editor, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>(settings, editor)) {
  connect(&settings, &SettingsClient::snapshotChanged, this, &SaverConfiguration::reconcile);
  connect(&settings, &SettingsClient::ownerChanged, this, &SaverConfiguration::reconcile);
  connect(&settings, &SettingsClient::stateChanged, this, &SaverConfiguration::reconcile);
  connect(&d->writer, &ConfirmedValueWriter::changed, this, &SaverConfiguration::changed);
  reconcile();
}
SaverConfiguration::~SaverConfiguration() = default;
void SaverConfiguration::setEntry(const Session::DesktopControls::ScreensaverCatalogEntry &entry) {
  d->entry = entry; reconcile();
}
void SaverConfiguration::reconcile() {
  const auto &snapshot = d->settings.snapshot();
  d->available = false; d->document = {}; d->error.clear();
  d->reducedMotion = d->reducedTransparency = true;
  d->textGrowth = 1.0;
  if (d->settings.state() == ClientState::Ready && snapshot && snapshot->owner == d->settings.currentOwner() &&
      !snapshot->epoch.isEmpty()) {
    const auto raw = snapshot->values.value(QString::fromLatin1(OptionsKey));
    if (raw.metaType().id() == QMetaType::QString && raw.toString().toUtf8().size() <= 32768) {
      QJsonParseError error{}; const auto json = QJsonDocument::fromJson(raw.toString().toUtf8(), &error);
      if (error.error == QJsonParseError::NoError && json.isObject() && json.object().size() <= 128) {
        const auto document = json.object(); bool valid = true;
        for (auto it = document.begin(); it != document.end(); ++it)
          if (!it.value().isObject() || it.value().toObject().size() > 64) { valid = false; break; }
        if (valid) { d->document = document; d->available = true; }
      }
    }
    d->reducedMotion = snapshot->values.value("accessibility.reducedMotion", true).toBool();
    d->reducedTransparency = snapshot->values.value("accessibility.reducedTransparency", true).toBool();
    // AGENT-CONTRACT (ADR-0458): same formula as ShellLayout::PanelTextGrowth
    // (this library does not link shell_layout); body = pointSize * textScale.
    const double body = snapshot->values.value("fonts.pointSize", 10.0).toDouble() *
        snapshot->values.value("accessibility.textScale", 1.0).toDouble();
    if (std::isfinite(body) && body > 0.0) d->textGrowth = std::clamp(body / 10.0, 1.0, 6.0);
    if (!d->available) d->error = tr("Saved screensaver options could not be decoded.");
  }
  d->values.clear();
  const auto stored = d->document.value(d->entry.token).toObject().toVariantMap();
  for (const auto &value : d->entry.configuration) {
    const auto row = value.toMap(); const auto key = row.value("key").toString();
    const auto selected = stored.value(key);
    d->values.insert(key, accepted(row, selected) ? selected : row.value("default"));
  }
  Q_EMIT changed();
}
QVariantMap SaverConfiguration::values() const { return d->values; }
QVariantList SaverConfiguration::rows() const {
  QVariantList rows;
  for (const auto &value : d->entry.configuration) {
    auto row = value.toMap(); row.insert("value", d->values.value(row.value("key").toString())); rows.append(row);
  }
  return rows;
}
bool SaverConfiguration::available() const { return d->available; }
bool SaverConfiguration::busy() const { return d->writer.busy(); }
bool SaverConfiguration::reducedMotion() const { return d->reducedMotion; }
bool SaverConfiguration::reducedTransparency() const { return d->reducedTransparency; }
double SaverConfiguration::textGrowth() const { return d->textGrowth; }
QString SaverConfiguration::errorText() const { return d->writer.error().isEmpty() ? d->error : d->writer.error(); }
bool SaverConfiguration::setValue(const QString &key, const QVariant &value) {
  if (!d->editor || !d->available || d->entry.token.isEmpty()) return false;
  for (const auto &field : d->entry.configuration) {
    const auto row = field.toMap();
    if (row.value("key").toString() != key || !accepted(row, value)) continue;
    auto options = d->document.value(d->entry.token).toObject();
    options.insert(key, QJsonValue::fromVariant(value)); auto document = d->document;
    document.insert(d->entry.token, options);
    const auto json = QJsonDocument(document).toJson(QJsonDocument::Compact);
    return json.size() <= 32768 && d->writer.write(QString::fromLatin1(OptionsKey), QString::fromUtf8(json));
  }
  return false;
}
bool SaverConfiguration::restoreDefaults() {
  if (!d->editor || !d->available || d->entry.token.isEmpty()) return false;
  auto document = d->document; document.remove(d->entry.token);
  return d->writer.write(QString::fromLatin1(OptionsKey), QString::fromUtf8(QJsonDocument(document).toJson(QJsonDocument::Compact)));
}
}

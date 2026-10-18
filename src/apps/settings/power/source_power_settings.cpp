// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/apps/settings_power/source_power_settings.h>
#include <qindaqt/session/idle_policy/source_preferences.h>
namespace QindaQt::Apps::SettingsPower {
namespace {
const QStringList Sources{QStringLiteral("ac"), QStringLiteral("battery"), QStringLiteral("lowBattery")};
struct Field {
  QString name, key;
  QStringList choices;
  enum Kind { Boolean, Choice, Seconds } kind;
};
const QList<Field> Fields{
  {QStringLiteral("lidEnabled"), QStringLiteral("power.lid.%1.nativeEnabled"), {}, Field::Boolean},
  {QStringLiteral("lidAction"), QStringLiteral("power.lid.%1.action"),
    {QStringLiteral("none"), QStringLiteral("suspend"), QStringLiteral("hibernate"), QStringLiteral("lock"), QStringLiteral("screen-off"), QStringLiteral("power-off")}, Field::Choice},
  {QStringLiteral("dockedAction"), QStringLiteral("power.lid.%1.dockedAction"),
    {QStringLiteral("none"), QStringLiteral("suspend"), QStringLiteral("hibernate"), QStringLiteral("lock"), QStringLiteral("screen-off"), QStringLiteral("power-off")}, Field::Choice},
  {QStringLiteral("sleepMode"), QStringLiteral("power.sleep.%1.mode"),
    {QStringLiteral("suspend"), QStringLiteral("hibernate"), QStringLiteral("hybrid-sleep"), QStringLiteral("suspend-then-hibernate")}, Field::Choice},
  {QStringLiteral("idleAction"), QStringLiteral("power.idle.%1.suspendAction"),
    {QStringLiteral("none"), QStringLiteral("suspend"), QStringLiteral("hibernate")}, Field::Choice},
  {QStringLiteral("idleSeconds"), QStringLiteral("power.idle.%1.suspendSeconds"), {}, Field::Seconds},
  {QStringLiteral("dimEnabled"), QStringLiteral("power.idle.%1.dimEnabled"), {}, Field::Boolean},
  {QStringLiteral("dimSeconds"), QStringLiteral("power.idle.%1.dimSeconds"), {}, Field::Seconds},
  {QStringLiteral("lockBeforeDisplayOff"), QStringLiteral("power.idle.%1.lockBeforeDisplayOff"), {}, Field::Boolean},
  {QStringLiteral("profile"), QStringLiteral("power.profile.%1"),
    {QStringLiteral("none"), QStringLiteral("balanced"), QStringLiteral("power-saver"), QStringLiteral("performance")}, Field::Choice},
};
const QString ProfileEnabled = QStringLiteral("power.profile.enabled");
const QString CriticalAction = QStringLiteral("power.critical.action");
const QString CriticalSeconds = QStringLiteral("power.critical.countdownSeconds");
const QStringList CriticalActions{QStringLiteral("none"), QStringLiteral("suspend"), QStringLiteral("hibernate"), QStringLiteral("power-off")};
bool valid(const Field &field, const QVariant &value) {
  if (field.kind == Field::Boolean) return value.metaType() == QMetaType::fromType<bool>();
  if (field.kind == Field::Choice)
    return value.metaType() == QMetaType::fromType<QString>() && field.choices.contains(value.toString());
  const int type = value.metaType().id();
  if (type != QMetaType::Int && type != QMetaType::UInt && type != QMetaType::LongLong && type != QMetaType::ULongLong) return false;
  bool ok = false; const auto seconds = value.toLongLong(&ok);
  return ok && seconds >= 0 && seconds <= 14400;
}
QString label(const QString &source) {
  if (source == QStringLiteral("ac")) return QObject::tr("On AC power");
  if (source == QStringLiteral("battery")) return QObject::tr("On battery");
  return QObject::tr("On low battery");
}
}
SourcePowerSettings::SourcePowerSettings(Power::PowerClient &power,
    Services::SettingsClient::SettingsClient &settings, QObject *parent)
    : QObject(parent), m_power(power), m_settings(settings), m_writer(settings) {
  connect(&settings, &Services::SettingsClient::SettingsClient::snapshotChanged, this, [this] {
    if (available()) m_lastConfirmed = m_settings.snapshot()->values;
    Q_EMIT changed();
  });
  connect(&settings, &Services::SettingsClient::SettingsClient::stateChanged, this, &SourcePowerSettings::changed);
  connect(&settings, &Services::SettingsClient::SettingsClient::ownerChanged, this, &SourcePowerSettings::changed);
  connect(&m_writer, &Services::SettingsClient::ConfirmedValueWriter::changed, this, &SourcePowerSettings::changed);
  connect(&power, &Power::PowerClient::snapshotChanged, this, &SourcePowerSettings::changed);
  connect(&power, &Power::PowerClient::stateChanged, this, &SourcePowerSettings::changed);
  connect(&power, &Power::PowerClient::idleInhibitorStateChanged, this, &SourcePowerSettings::changed);
  if (available()) m_lastConfirmed = m_settings.snapshot()->values;
}
QStringList SourcePowerSettings::scopedKeys() {
  QStringList keys{ProfileEnabled, CriticalAction, CriticalSeconds};
  for (const auto &source : Sources) for (const auto &field : Fields) keys << field.key.arg(source);
  return keys;
}
bool SourcePowerSettings::available() const {
  const auto &s = m_settings.snapshot();
  if (m_settings.state() != Services::SettingsClient::ClientState::Ready || !s ||
      s->owner != m_settings.currentOwner() || s->owner.isEmpty() || s->epoch.isEmpty() ||
      s->values.value(ProfileEnabled).metaType() != QMetaType::fromType<bool>()) return false;
  for (const auto &source : Sources) for (const auto &field : Fields)
    if (!valid(field, s->values.value(field.key.arg(source)))) return false;
  const auto action = s->values.value(CriticalAction);
  const auto seconds = s->values.value(CriticalSeconds);
  return action.metaType() == QMetaType::fromType<QString>() && CriticalActions.contains(action.toString()) &&
      valid({{}, {}, {}, Field::Seconds}, seconds) && seconds.toInt() >= 5 && seconds.toInt() <= 300;
}
QVariantMap SourcePowerSettings::displayValues() const {
  return available() ? m_settings.snapshot()->values : m_lastConfirmed;
}
QVariantMap SourcePowerSettings::criticalRules() const {
  const auto v = displayValues();
  if (v.isEmpty()) return {};
  return {{QStringLiteral("action"), v.value(CriticalAction)}, {QStringLiteral("seconds"), v.value(CriticalSeconds)}};
}
bool SourcePowerSettings::nativeIdleReady() const {
  return (m_power.state() == Power::PowerClientState::Ready || m_power.state() == Power::PowerClientState::Degraded)
      && m_power.hasIdleInhibitorState() && m_power.supportedIdleInhibitorScopes().toInt() == 7;
}
bool SourcePowerSettings::profilesEnabled() const {
  return displayValues().value(ProfileEnabled).toBool();
}
QVariantList SourcePowerSettings::sourceRows() const {
  QVariantList rows;
  QString active;
  if (m_power.hasSnapshot() && (m_power.state() == Power::PowerClientState::Ready || m_power.state() == Power::PowerClientState::Degraded)) {
    const auto source = Session::IdlePolicy::selectPowerSourceProfile(m_power.snapshot());
    if (source) active = Session::IdlePolicy::powerSourceProfileKey(*source);
  }
  const bool confirmed = available(); const auto values = displayValues();
  for (const auto &source : Sources) {
    QVariantMap row{{QStringLiteral("source"), source}, {QStringLiteral("label"), label(source)},
      {QStringLiteral("active"), source == active}, {QStringLiteral("confirmed"), confirmed}};
    if (!values.isEmpty()) for (const auto &field : Fields)
      row.insert(field.name, values.value(field.key.arg(source)));
    rows << row;
  }
  return rows;
}
QString SourcePowerSettings::statusText() const {
  if (busy()) return tr("Waiting for confirmed power settings…");
  if (!available()) return tr("Power rules are unavailable until Settings confirms them.");
  if (!nativeIdleReady()) return tr("Rules are saved. The native idle handler is not active in this session.");
  return tr("Native idle handling is ready. Custom lid rules require their switch; otherwise the system handles the lid and power button.");
}
bool SourcePowerSettings::setPreference(const QString &source, const QString &name, const QVariant &value) {
  if (!available() || !Sources.contains(source)) return false;
  for (const auto &field : Fields) if (field.name == name && valid(field, value))
    return m_writer.write(field.key.arg(source), field.kind == Field::Seconds ? QVariant::fromValue<qint64>(value.toLongLong()) : value);
  return false;
}
bool SourcePowerSettings::setSeconds(const QString &source, const QString &name, int seconds) {
  for (const auto &field : Fields) if (field.name == name && field.kind == Field::Seconds)
    return setPreference(source, name, seconds);
  return false;
}
bool SourcePowerSettings::setCriticalAction(const QString &action) {
  return available() && CriticalActions.contains(action) && m_writer.write(CriticalAction, action);
}
bool SourcePowerSettings::setCriticalSeconds(int seconds) {
  return available() && seconds >= 5 && seconds <= 300 && m_writer.write(CriticalSeconds, QVariant::fromValue<qint64>(seconds));
}
bool SourcePowerSettings::setProfilesEnabled(bool enabled) {
  return available() && m_writer.write(ProfileEnabled, enabled);
}
}

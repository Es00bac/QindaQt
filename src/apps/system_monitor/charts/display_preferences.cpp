// SPDX-License-Identifier: GPL-3.0-or-later
#include "display_preferences.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

#include <cmath>

namespace QindaQt::SystemMonitor {

namespace {

const QStringList kChartScopes{
    QStringLiteral("cpu.trace"),     QStringLiteral("memory.trace"),
    QStringLiteral("network.trace"), QStringLiteral("disks.trace"),
    QStringLiteral("gpu.trace"),     QStringLiteral("sensors.trace")};
const QStringList kValueScopes{
    QStringLiteral("cpu.total"),     QStringLiteral("memory.used"),
    QStringLiteral("gpu.busy"),      QStringLiteral("gpu.power"),
    QStringLiteral("gpu.temperature"), QStringLiteral("gpu.memory")};

const QVariantList kStyles{QStringLiteral("line"), QStringLiteral("area"),
                           QStringLiteral("stacked"), QStringLiteral("bars"),
                           QStringLiteral("step"), QStringLiteral("mirrored")};
const QVariantList kWindows{30, 60, 300, 900};
const QVariantList kScales{QStringLiteral("auto"), QStringLiteral("fixed"),
                           QStringLiteral("log")};
const QVariantList kValueDisplays{QStringLiteral("readout"), QStringLiteral("bar"),
                                  QStringLiteral("gauge"), QStringLiteral("spark")};
const QVariantList kSensorDisplays{QStringLiteral("readout"), QStringLiteral("gauge"),
                                   QStringLiteral("trend")};

bool isSensor(const QString &scope) {
  return scope.startsWith(QLatin1String("sensor:")) && scope.size() > 7;
}

QString storedScalar(const QVariant &v) { return v.toString(); }

} // namespace

DisplayPreferences::DisplayPreferences(QSettings *settings, QString storageKey,
                                       QObject *parent)
    : QObject(parent), m_injected(settings), m_key(std::move(storageKey)) {
  load();
}

QVariantMap DisplayPreferences::defaultsFor(const QString &scope) const {
  QVariantMap d;
  if (kChartScopes.contains(scope)) {
    // Fixed 0-100 only makes sense for graphs of a percentage; rate and
    // sensor graphs default to auto so a quiet link is not a flat line.
    const bool percent = scope == QLatin1String("cpu.trace")
                         || scope == QLatin1String("memory.trace")
                         || scope == QLatin1String("gpu.trace");
    QString style = QStringLiteral("area");
    if (scope == QLatin1String("network.trace")) {
      style = QStringLiteral("mirrored");
    } else if (scope == QLatin1String("sensors.trace")) {
      style = QStringLiteral("line");
    }
    d = {{QStringLiteral("style"), style},
         {QStringLiteral("window"), 60},
         {QStringLiteral("grid"), true},
         {QStringLiteral("scale"), percent ? QStringLiteral("fixed")
                                           : QStringLiteral("auto")},
         {QStringLiteral("legend"), true},
         {QStringLiteral("smooth"), false}};
  } else if (kValueScopes.contains(scope)) {
    d = {{QStringLiteral("display"),
          scope == QLatin1String("cpu.total") || scope == QLatin1String("gpu.busy")
              ? QStringLiteral("bar") : QStringLiteral("readout")}};
  } else if (scope == QLatin1String("cpu.cores")) {
    d = {{QStringLiteral("coreView"), QStringLiteral("bars")}};
  } else if (scope == QLatin1String("global")) {
    d = {{QStringLiteral("unit"), QStringLiteral("C")}};
  } else if (isSensor(scope)) {
    d = {{QStringLiteral("visible"), true},
         {QStringLiteral("display"), QStringLiteral("readout")}};
  }
  return d;
}

QVariant DisplayPreferences::normalize(const QString &scope, const QString &key,
                                       const QVariant &value) const {
  const QVariantMap defaults = defaultsFor(scope);
  const bool thresholdKey =
      isSensor(scope)
      && (key == QLatin1String("warn") || key == QLatin1String("crit"));
  if (!defaults.contains(key) && !thresholdKey) {
    return {};
  }
  if (thresholdKey) {
    bool ok = false;
    const double v = value.toDouble(&ok);
    return ok && std::isfinite(v) ? QVariant(v) : QVariant();
  }
  const QVariant &fallback = defaults.value(key);
  if (fallback.typeId() == QMetaType::Bool) {
    if (value.typeId() == QMetaType::Bool) {
      return value;
    }
    return {};
  }
  if (key == QLatin1String("window")) {
    bool ok = false;
    const int seconds = value.toInt(&ok);
    return ok && kWindows.contains(seconds) ? QVariant(seconds) : QVariant();
  }
  const QVariantList allowed = choices(scope, key);
  const QString text = storedScalar(value);
  return allowed.contains(text) && value.typeId() == QMetaType::QString
             ? QVariant(text) : QVariant();
}

QVariantList DisplayPreferences::choices(const QString &scope,
                                         const QString &key) const {
  const bool chart = kChartScopes.contains(scope);
  if (chart && key == QLatin1String("style")) {
    return kStyles;
  }
  if (chart && key == QLatin1String("window")) {
    return kWindows;
  }
  if (chart && key == QLatin1String("scale")) {
    return kScales;
  }
  if (key == QLatin1String("display")) {
    if (kValueScopes.contains(scope)) {
      return kValueDisplays;
    }
    if (isSensor(scope)) {
      return kSensorDisplays;
    }
  }
  if (scope == QLatin1String("cpu.cores") && key == QLatin1String("coreView")) {
    return {QStringLiteral("bars"), QStringLiteral("heatmap")};
  }
  if (scope == QLatin1String("global") && key == QLatin1String("unit")) {
    return {QStringLiteral("C"), QStringLiteral("F")};
  }
  return {};
}

QVariantMap DisplayPreferences::options(const QString &scope) const {
  QVariantMap out = defaultsFor(scope);
  const QVariantMap over = m_overrides.value(scope);
  for (auto it = over.cbegin(); it != over.cend(); ++it) {
    out.insert(it.key(), it.value());
  }
  return out;
}

QVariant DisplayPreferences::value(const QString &scope, const QString &key) const {
  return options(scope).value(key);
}

bool DisplayPreferences::setValue(const QString &scope, const QString &key,
                                  const QVariant &value) {
  const QVariant clean = normalize(scope, key, value);
  if (!clean.isValid()) {
    return false;
  }
  const QVariantMap defaults = defaultsFor(scope);
  QVariantMap &entry = m_overrides[scope];
  const bool same = defaults.contains(key) && defaults.value(key) == clean;
  if (same) {
    entry.remove(key);
  } else {
    entry.insert(key, clean);
  }
  if (entry.isEmpty()) {
    m_overrides.remove(scope);
  }
  save();
  ++m_revision;
  Q_EMIT changed();
  return true;
}

void DisplayPreferences::clearValue(const QString &scope, const QString &key) {
  auto it = m_overrides.find(scope);
  if (it == m_overrides.end() || !it->contains(key)) {
    return;
  }
  it->remove(key);
  if (it->isEmpty()) {
    m_overrides.erase(it);
  }
  save();
  ++m_revision;
  Q_EMIT changed();
}

void DisplayPreferences::resetScope(const QString &scope) {
  if (m_overrides.remove(scope) == 0) {
    return;
  }
  save();
  ++m_revision;
  Q_EMIT changed();
}

void DisplayPreferences::reset() {
  m_overrides.clear();
  save();
  ++m_revision;
  Q_EMIT changed();
}

QVariant DisplayPreferences::read(const QString &path) const {
  if (m_injected != nullptr) {
    return m_injected->value(path);
  }
  QSettings settings;
  return settings.value(path);
}

void DisplayPreferences::write(const QString &path, const QVariant &json) {
  if (m_injected != nullptr) {
    m_injected->setValue(path, json);
    m_injected->sync();
    return;
  }
  QSettings settings;
  settings.setValue(path, json);
}

void DisplayPreferences::save() {
  QJsonObject root;
  for (auto it = m_overrides.cbegin(); it != m_overrides.cend(); ++it) {
    root.insert(it.key(), QJsonObject::fromVariantMap(it.value()));
  }
  write(m_key + QStringLiteral("/prefs"),
        QString::fromUtf8(QJsonDocument(QJsonObject{{QStringLiteral("version"), 1},
                                                    {QStringLiteral("scopes"), root}})
                              .toJson(QJsonDocument::Compact)));
}

void DisplayPreferences::load() {
  const QJsonDocument doc = QJsonDocument::fromJson(
      read(m_key + QStringLiteral("/prefs")).toString().toUtf8());
  const QJsonObject scopes = doc.object().value(QStringLiteral("scopes")).toObject();
  for (auto scope = scopes.begin(); scope != scopes.end(); ++scope) {
    const QVariantMap values = scope.value().toObject().toVariantMap();
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
      // The same gate as setValue: stored data is untrusted input.
      const QVariant clean = normalize(scope.key(), it.key(), it.value());
      if (clean.isValid() && defaultsFor(scope.key()).value(it.key()) != clean) {
        m_overrides[scope.key()].insert(it.key(), clean);
      }
    }
  }
}

} // namespace QindaQt::SystemMonitor

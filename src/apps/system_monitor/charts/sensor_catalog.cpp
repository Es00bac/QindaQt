// SPDX-License-Identifier: GPL-3.0-or-later
#include "sensor_catalog.h"

#include "display_preferences.h"

#include <QCoreApplication>
#include <QHash>

#include <algorithm>
#include <cmath>

namespace QindaQt::SystemMonitor {

namespace {

int kindRank(const QString &kind) {
  static const QStringList order{QStringLiteral("temperature"), QStringLiteral("fan"),
                                 QStringLiteral("power"), QStringLiteral("voltage")};
  const int index = int(order.indexOf(kind));
  return index < 0 ? int(order.size()) : index;
}

// "pci:0000:01:00.0/temp1_input" -> "0000:01:00.0". Only used to tell apart
// two groups that share a chip name.
QString deviceSuffix(const QString &group) {
  const qsizetype colon = group.indexOf(QLatin1Char(':'));
  const QString rest = colon >= 0 ? group.mid(colon + 1) : group;
  const qsizetype slash = rest.lastIndexOf(QLatin1Char('/'));
  return slash >= 0 ? rest.mid(slash + 1) : rest;
}

QString text(double shown, int decimals, const QString &unit) {
  return QString::number(shown, 'f', decimals) + QLatin1Char(' ') + unit;
}

std::optional<double> optional(const QVariant &v) {
  bool ok = false;
  const double d = v.toDouble(&ok);
  if (!v.isValid() || v.isNull() || !ok || !std::isfinite(d)) {
    return std::nullopt;
  }
  return d;
}

} // namespace

SensorCatalog::SensorCatalog(DisplayPreferences *preferences, QObject *parent)
    : QObject(parent), m_preferences(preferences) {}

QVariantList SensorCatalog::groups(const QVariantList &sensors) {
  QHash<QString, QVariantList> byGroup;
  QHash<QString, QString> chips;
  for (const QVariant &entry : sensors) {
    const QVariantMap sensor = entry.toMap();
    QString group = sensor.value(QStringLiteral("group")).toString();
    if (group.isEmpty()) {
      group = QStringLiteral("chip:") + sensor.value(QStringLiteral("chip")).toString();
    }
    byGroup[group].append(sensor);
    chips.insert(group, sensor.value(QStringLiteral("chip")).toString());
  }
  QHash<QString, int> chipUse;
  for (auto it = chips.cbegin(); it != chips.cend(); ++it) {
    ++chipUse[it.value()];
  }
  struct Row final {
    QString title;
    QString id;
    QVariantList sensors;
  };
  QList<Row> rows;
  for (auto it = byGroup.begin(); it != byGroup.end(); ++it) {
    QString title = chips.value(it.key());
    if (title.isEmpty()) {
      title = QCoreApplication::translate("SensorCatalog", "Unnamed device");
    }
    if (chipUse.value(chips.value(it.key())) > 1) {
      title += QStringLiteral(" (") + deviceSuffix(it.key()) + QLatin1Char(')');
    }
    QVariantList list = it.value();
    std::stable_sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
      const QVariantMap x = a.toMap();
      const QVariantMap y = b.toMap();
      const int rx = kindRank(x.value(QStringLiteral("kind")).toString());
      const int ry = kindRank(y.value(QStringLiteral("kind")).toString());
      if (rx != ry) {
        return rx < ry;
      }
      return x.value(QStringLiteral("id")).toString()
             < y.value(QStringLiteral("id")).toString();
    });
    rows.append({title, it.key(), list});
  }
  std::sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
    const int c = a.title.compare(b.title, Qt::CaseInsensitive);
    return c != 0 ? c < 0 : a.id < b.id;
  });
  QVariantList out;
  for (const Row &row : rows) {
    out.append(QVariantMap{{QStringLiteral("id"), row.id},
                           {QStringLiteral("title"), row.title},
                           {QStringLiteral("sensors"), row.sensors}});
  }
  return out;
}

SensorThresholds SensorCatalog::defaultThresholds(const QVariantMap &sensor) {
  return {optional(sensor.value(QStringLiteral("max"))),
          optional(sensor.value(QStringLiteral("crit")))};
}

int SensorCatalog::level(double value, const QVariant &warn, const QVariant &crit) {
  if (std::isnan(value)) {
    return 0;
  }
  const auto c = optional(crit);
  if (c.has_value() && value >= *c) {
    return 2;
  }
  const auto w = optional(warn);
  return w.has_value() && value >= *w ? 1 : 0;
}

double SensorCatalog::displayValue(double value, const QString &sensorUnit,
                                   const QString &unitPreference) {
  return sensorUnit == QLatin1String("C") && unitPreference == QLatin1String("F")
             ? value * 9.0 / 5.0 + 32.0 : value;
}

QString SensorCatalog::displayUnit(const QString &sensorUnit,
                                   const QString &unitPreference) {
  if (sensorUnit == QLatin1String("C")) {
    return unitPreference == QLatin1String("F") ? QStringLiteral("°F")
                                                : QStringLiteral("°C");
  }
  return sensorUnit;
}

QVariantMap SensorCatalog::thresholdsFor(const QVariantMap &sensor) const {
  const QString scope = QStringLiteral("sensor:") + sensor.value(QStringLiteral("id")).toString();
  const QVariantMap opts = m_preferences->options(scope);
  const SensorThresholds defaults = defaultThresholds(sensor);
  const auto warn = opts.contains(QStringLiteral("warn"))
                        ? optional(opts.value(QStringLiteral("warn"))) : defaults.warn;
  const auto crit = opts.contains(QStringLiteral("crit"))
                        ? optional(opts.value(QStringLiteral("crit"))) : defaults.crit;
  QVariantMap out;
  if (warn.has_value()) {
    out.insert(QStringLiteral("warn"), *warn);
  }
  if (crit.has_value()) {
    out.insert(QStringLiteral("crit"), *crit);
  }
  out.insert(QStringLiteral("warnIsDefault"), !opts.contains(QStringLiteral("warn")));
  out.insert(QStringLiteral("critIsDefault"), !opts.contains(QStringLiteral("crit")));
  return out;
}

QVariantMap SensorCatalog::describe(const QVariantMap &sensor) const {
  const QString scope = QStringLiteral("sensor:") + sensor.value(QStringLiteral("id")).toString();
  const QVariantMap opts = m_preferences->options(scope);
  const QString unitPref = m_preferences->value(QStringLiteral("global"),
                                                QStringLiteral("unit")).toString();
  const QString nativeUnit = sensor.value(QStringLiteral("unit")).toString();
  const QVariantMap thresholds = thresholdsFor(sensor);
  const auto value = optional(sensor.value(QStringLiteral("value")));
  const double shown = value.has_value()
                           ? displayValue(*value, nativeUnit, unitPref) : std::nan("");
  const QString unit = displayUnit(nativeUnit, unitPref);
  const int decimals = sensor.value(QStringLiteral("kind")).toString()
                               == QLatin1String("fan") ? 0
                       : sensor.value(QStringLiteral("kind")).toString()
                               == QLatin1String("voltage") ? 2 : 1;
  QVariantMap out = sensor;
  out.insert(QStringLiteral("visible"), opts.value(QStringLiteral("visible")));
  out.insert(QStringLiteral("display"), opts.value(QStringLiteral("display")));
  out.insert(QStringLiteral("warn"), thresholds.value(QStringLiteral("warn")));
  out.insert(QStringLiteral("crit"), thresholds.value(QStringLiteral("crit")));
  out.insert(QStringLiteral("level"),
             value.has_value() ? level(*value, thresholds.value(QStringLiteral("warn")),
                                       thresholds.value(QStringLiteral("crit"))) : 0);
  out.insert(QStringLiteral("shown"), shown);
  out.insert(QStringLiteral("shownUnit"), unit);
  out.insert(QStringLiteral("text"),
             value.has_value() ? text(shown, decimals, unit)
                               : QStringLiteral("—"));
  return out;
}

} // namespace QindaQt::SystemMonitor

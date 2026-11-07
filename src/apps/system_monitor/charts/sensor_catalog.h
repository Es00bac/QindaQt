// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <optional>

namespace QindaQt::SystemMonitor {

class DisplayPreferences;

struct SensorThresholds final {
  std::optional<double> warn;
  std::optional<double> crit;
};

/**
 * Turns the hardware sampler's flat sensor list into what the Sensors panel
 * shows: groups by chip/device, per-sensor effective settings (visibility,
 * display kind, unit, thresholds) and the colour level a reading earns.
 *
 * Policy only: values come from the sampler, choices from DisplayPreferences,
 * drawing is QML. The pure functions are static so they are testable without
 * a QObject graph.
 *
 * Threshold rule (AGENT-CONTRACT with hardware_sampler.cpp): the sampler's
 * `max` is the default warning threshold and `crit` the default critical
 * one, each only when the driver published it. A user value replaces the
 * default per side; absence on both sides means the sensor is never
 * coloured by threshold. Thresholds are held in the sensor's native unit
 * (degC for temperatures) regardless of the display unit.
 */
class SensorCatalog final : public QObject {
  Q_OBJECT

public:
  explicit SensorCatalog(DisplayPreferences *preferences, QObject *parent = nullptr);

  /// [{id, title, sensors: [sensor...]}], groups sorted by title and
  /// sensors by kind then name. Two groups with the same chip name get the
  /// device address appended so they stay distinguishable.
  Q_INVOKABLE [[nodiscard]] static QVariantList groups(const QVariantList &sensors);

  [[nodiscard]] static SensorThresholds
  defaultThresholds(const QVariantMap &sensor);
  /// 0 normal, 1 warning, 2 critical.
  Q_INVOKABLE [[nodiscard]] static int level(double value, const QVariant &warn,
                                             const QVariant &crit);
  /// degC to the chosen unit ("C" or "F"); other units pass through.
  Q_INVOKABLE [[nodiscard]] static double displayValue(double value,
                                                       const QString &sensorUnit,
                                                       const QString &unitPreference);
  Q_INVOKABLE [[nodiscard]] static QString displayUnit(const QString &sensorUnit,
                                                       const QString &unitPreference);

  /// The sensor with its effective settings merged in: visible, display,
  /// warn, crit (absent when none), level, shown (converted number),
  /// shownUnit and text ("52.0 °C"). Reads preferences, so QML bindings
  /// should also depend on DisplayPreferences.revision.
  Q_INVOKABLE [[nodiscard]] QVariantMap describe(const QVariantMap &sensor) const;
  /// Effective warn/crit as shown units, for the thresholds editor.
  Q_INVOKABLE [[nodiscard]] QVariantMap thresholdsFor(const QVariantMap &sensor) const;

private:
  DisplayPreferences *m_preferences;
};

} // namespace QindaQt::SystemMonitor

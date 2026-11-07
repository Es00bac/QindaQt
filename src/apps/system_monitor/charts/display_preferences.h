// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QVariantMap>

#include <memory>

namespace QindaQt::SystemMonitor {

/**
 * How each panel's graphs, value readouts and sensors are displayed, and the
 * one place those choices are validated, defaulted and persisted.
 *
 * Presentation-free: QML reads effective options through options()/value()
 * and writes through setValue(); nothing here knows what a chart looks like.
 * Persistence deliberately reuses what the dock arrangement uses
 * (ADR-0108/0220: QSettings under the "qindaqt/system-monitor/" key space,
 * one JSON string), so there is no second store -- see ADR-0449.
 *
 * Scopes (AGENT-CONTRACT with qml/): chart scopes `cpu.trace`,
 * `memory.trace`, `network.trace`, `disks.trace`, `gpu.trace`,
 * `sensors.trace`; `cpu.cores`; value scopes `cpu.total`, `memory.used`,
 * `gpu.busy`, `gpu.power`, `gpu.temperature`, `gpu.memory`; `global`;
 * and `sensor:<id>` per sensor. Unknown scopes and invalid values are
 * rejected, so a corrupt or hand-edited settings file degrades to defaults
 * rather than reaching the renderer.
 *
 * Threading: GUI thread. Ownership: does not own an injected QSettings.
 */
class DisplayPreferences final : public QObject {
  Q_OBJECT
  Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
  /// `settings` null means a default-constructed QSettings per access (the
  /// application's own organisation/name, like Tk.DockModel). Tests inject.
  explicit DisplayPreferences(
      QSettings *settings = nullptr,
      QString storageKey = QStringLiteral("qindaqt/system-monitor/display"),
      QObject *parent = nullptr);

  [[nodiscard]] int revision() const { return m_revision; }

  /// Effective options for a scope: defaults overlaid with the user's
  /// overrides. Empty for an unknown scope. Sensor scopes carry `warn` and
  /// `crit` only when the user set them (absence means "use the sampler's").
  Q_INVOKABLE [[nodiscard]] QVariantMap options(const QString &scope) const;
  Q_INVOKABLE [[nodiscard]] QVariant value(const QString &scope,
                                           const QString &key) const;
  /// Returns false and changes nothing for an unknown scope/key or a value
  /// outside the key's domain. Setting a value equal to the default stores
  /// nothing, so a later change of default reaches that user.
  Q_INVOKABLE bool setValue(const QString &scope, const QString &key,
                            const QVariant &value);
  /// Drops one override (used to clear a user threshold).
  Q_INVOKABLE void clearValue(const QString &scope, const QString &key);
  /// Drops every override of one scope (a panel's "reset this graph").
  Q_INVOKABLE void resetScope(const QString &scope);
  /// Drops every override and the persisted copy ("Reset display options").
  Q_INVOKABLE void reset();
  [[nodiscard]] bool hasOverrides() const { return !m_overrides.isEmpty(); }

  /// Allowed values for a key in a scope, for building option menus. Empty
  /// for free-form keys (warn, crit) and unknown pairs.
  Q_INVOKABLE [[nodiscard]] QVariantList choices(const QString &scope,
                                                 const QString &key) const;

Q_SIGNALS:
  void changed();

private:
  [[nodiscard]] QVariantMap defaultsFor(const QString &scope) const;
  [[nodiscard]] QVariant normalize(const QString &scope, const QString &key,
                                   const QVariant &value) const;
  [[nodiscard]] QVariant read(const QString &path) const;
  void write(const QString &path, const QVariant &json);
  void load();
  void save();

  QSettings *m_injected;
  QString m_key;
  QHash<QString, QVariantMap> m_overrides;
  int m_revision = 0;
};

} // namespace QindaQt::SystemMonitor

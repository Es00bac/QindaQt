// SPDX-License-Identifier: LGPL-3.0-or-later
#include "battery_projection_p.h"
#include <cmath>
namespace QindaQt::Screensaver::Detail {
QVariantMap projectPowerBattery(QVariantMap aggregate,const Power::Snapshot *current) {
  for (const auto *key:{"batteryPercent","batteryState","batteryPowerWatts"}) aggregate.remove(QLatin1String(key));
  if (!current || !current->wireValid || !current->capabilities.testFlag(Power::Capability::Supplies)
      || (current->availability!=Power::Availability::Ready && current->availability!=Power::Availability::Degraded)
      || !current->composite.present) return aggregate;
  const auto &battery=current->composite;
  if (battery.percentageKnown && std::isfinite(battery.percentage) && battery.percentage>=0 && battery.percentage<=100)
    aggregate.insert("batteryPercent",battery.percentage);
  if (battery.netRateKnown && std::isfinite(battery.netRateWatts)) aggregate.insert("batteryPowerWatts",std::abs(battery.netRateWatts));
  QString state;
  switch (battery.state) {
  case Power::ChargeState::Charging: state=QStringLiteral("Charging"); break;
  case Power::ChargeState::Discharging: state=QStringLiteral("Discharging"); break;
  case Power::ChargeState::Empty: state=QStringLiteral("Empty"); break;
  case Power::ChargeState::FullyCharged: state=QStringLiteral("Full"); break;
  case Power::ChargeState::PendingCharge: state=QStringLiteral("Pending charge"); break;
  case Power::ChargeState::PendingDischarge: state=QStringLiteral("Pending discharge"); break;
  case Power::ChargeState::Unknown: break;
  }
  if (!state.isEmpty()) aggregate.insert("batteryState",state);
  return aggregate;
}
}

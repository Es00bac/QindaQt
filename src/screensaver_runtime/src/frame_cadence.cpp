// SPDX-License-Identifier: LGPL-3.0-or-later
#include "frame_cadence_p.h"
namespace QindaQt::Screensaver::Detail {
int frameCadence(QStringView quality,const Power::Snapshot *power,
                 QStringView batteryState,bool telemetryFresh) {
  if (quality==u"smooth") return 60;
  if (quality==u"quiet") return 24;
  if (quality!=u"automatic") return 30;
  if (power && power->wireValid && power->availability==Power::Availability::Ready) {
    if (power->capabilities.testFlag(Power::Capability::Profiles)) {
      const auto &profile=power->profiles.activeProfileId;
      if (profile=="power-saver") return 24;
      if (profile=="performance") return 60;
      if (profile=="balanced") return 30;
    }
    if (power->source.onBattery) return 24;
    if (power->source.acPresent) return 60;
  }
  if (telemetryFresh) {
    if (batteryState==u"Discharging") return 24;
    if (batteryState==u"Charging" || batteryState==u"Full") return 60;
  }
  return 30;
}
}

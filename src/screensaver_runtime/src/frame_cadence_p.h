// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/services/power_protocol/power_types.h>
#include <QStringView>
namespace QindaQt::Screensaver::Detail {
// Pure policy over borrowed current-owner truth. Null power and stale telemetry
// mean unknown; no service access, authority mutation, timers or retained cache.
int frameCadence(QStringView quality,const Power::Snapshot *power,
                 QStringView batteryState,bool telemetryFresh);
}

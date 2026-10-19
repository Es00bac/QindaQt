// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/services/power_protocol/power_types.h>
#include <QVariantMap>
namespace QindaQt::Screensaver::Detail {
// Borrow only a validated current-owner snapshot; nullptr retires all battery
// fields. Pure projection, with no service access, cache, writes or firmware IO.
QVariantMap projectPowerBattery(QVariantMap aggregate,const Power::Snapshot *current);
}

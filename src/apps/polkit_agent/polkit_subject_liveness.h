// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

namespace QindaQt::Apps::PolkitAgent {

// Reads field 22 (starttime, clock ticks since boot) of <procRoot>/<pid>/stat.
// Returns 0 when the pid is unreadable. Together with the pid it identifies a
// process across pid reuse.
[[nodiscard]] quint64 processStartTicks(const QString &procRoot, qint64 pid);

// False only when the process is provably gone: its stat is unreadable, or its
// start time differs from the one captured with the request. pid <= 0 or a
// capture of 0 (never readable) is "unknown" and counts as alive, so a request
// is never dropped on missing information.
[[nodiscard]] bool isProcessStillAlive(const QString &procRoot, qint64 pid,
                                       quint64 capturedStartTicks);

} // namespace QindaQt::Apps::PolkitAgent

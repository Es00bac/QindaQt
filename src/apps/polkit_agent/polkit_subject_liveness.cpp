// SPDX-License-Identifier: GPL-3.0-or-later
#include "polkit_subject_liveness.h"

#include <QByteArray>
#include <QFile>
#include <QList>

namespace QindaQt::Apps::PolkitAgent {

quint64 processStartTicks(const QString &procRoot, qint64 pid)
{
    if (pid <= 0) {
        return 0;
    }
    QFile file(QStringLiteral("%1/%2/stat").arg(procRoot).arg(pid));
    if (!file.open(QIODevice::ReadOnly)) {
        return 0;
    }
    const QByteArray data = file.readAll();
    // AGENT-GUARD: comm (field 2) may contain spaces and ')'; fields are only
    // countable after the LAST ')'. After it, field 3 (state) is index 0, so
    // starttime (field 22) is index 19.
    const qsizetype close = data.lastIndexOf(')');
    if (close < 0) {
        return 0;
    }
    const QList<QByteArray> fields = data.mid(close + 1).trimmed().split(' ');
    if (fields.size() <= 19) {
        return 0;
    }
    bool ok = false;
    const quint64 ticks = fields.at(19).toULongLong(&ok);
    return ok ? ticks : 0;
}

bool isProcessStillAlive(const QString &procRoot, qint64 pid, quint64 capturedStartTicks)
{
    if (pid <= 0 || capturedStartTicks == 0) {
        return true;
    }
    return processStartTicks(procRoot, pid) == capturedStartTicks;
}

} // namespace QindaQt::Apps::PolkitAgent

// SPDX-License-Identifier: GPL-3.0-or-later
#include "reason_registry.h"
namespace qindaqt::keyring::service {
namespace {
// Counts code points; a lone surrogate cannot be encoded as UTF-8 for QMP3.
std::optional<qsizetype> characters(const QString &text) {
    qsizetype count = 0;
    for (qsizetype i = 0; i < text.size(); ++i, ++count) {
        const QChar c = text.at(i);
        if (c.isHighSurrogate() && i + 1 < text.size() && text.at(i + 1).isLowSurrogate()) ++i;
        else if (c.isSurrogate()) return std::nullopt;
    }
    return count;
}
QString describe(const ProcessRef &process) {
    const auto name = executableBasename(process.executable);
    return QStringLiteral("%1 (PID %2)").arg(name.isEmpty() ? QStringLiteral("process") : name).arg(process.pid);
}
}
std::optional<QString> ReasonRegistry::normalise(const QString &reason) {
    const auto text = reason.simplified();
    const auto count = characters(text);
    if (!count || *count > MaxReasonCharacters) return std::nullopt;
    if (text.toUtf8().size() > protocol::MaxPromptReasonBytes) return std::nullopt;
    return text;
}
bool ReasonRegistry::declare(const QString &owner, const ProcessRef &declarer, const QString &reason) {
    if (!owner.startsWith(':')) return false;
    const auto text = normalise(reason);
    if (!text) return false;
    if (text->isEmpty()) { live_.erase(owner); return true; }   // Withdrawal.
    if (!declarer.pid || !declarer.started) return false;
    if (!live_.contains(owner) && size() >= MaxLiveDeclarations) return false;
    live_.insert_or_assign(owner, Declaration{declarer, ResolvedReason{*text, describe(declarer)}, ++sequence_});
    return true;
}
void ReasonRegistry::forget(const QString &owner) { live_.erase(owner); }
std::optional<ResolvedReason> ReasonRegistry::resolve(const QList<ProcessRef> &lineage) const {
    for (const auto &process : lineage) {
        if (!process.pid || !process.started) continue;
        const Declaration *newest = nullptr;
        for (const auto &[owner, declaration] : live_) {
            (void)owner;
            if (declaration.process.pid == process.pid && declaration.process.started == process.started
                && (!newest || declaration.sequence > newest->sequence)) newest = &declaration;
        }
        if (newest) return newest->reason;
    }
    return std::nullopt;
}
}

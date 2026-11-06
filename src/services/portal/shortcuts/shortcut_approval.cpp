// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shortcut_approval.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QUuid>
namespace QindaQt::Services::Portal {
namespace {
// Fixed namespace of approval ids. Changing it orphans every stored approval.
const QUuid approvalNamespace(QStringLiteral("{7fe08118-3be9-4a8b-9981-b6cfe4d770ae}"));
constexpr qsizetype maximumRecordBytes = 65536;
std::optional<QKeySequence> portableKey(const QJsonValue &value) {
  if (!value.isString() || value.toString().size() > 256)
    return {};
  const QKeySequence key(value.toString(), QKeySequence::PortableText);
  if (key.toString(QKeySequence::PortableText) != value.toString() ||
      (!key.isEmpty() && key[0].key() == Qt::Key_unknown))
    return {};
  return key;
}
const RememberedShortcut *rememberedFor(const ShortcutDraft &draft,
                                        const ShortcutApproval &approval) {
  for (const auto &row : approval.shortcuts)
    if (row.id == draft.id)
      return row.description == draft.description && row.preferred == draft.key ? &row
                                                                                   : nullptr;
  return nullptr;
}
} // namespace
QString shortcutApprovalIdentity(const QString &app, const QString &sessionPath) {
  return app.isEmpty() ? QStringLiteral("token:") + sessionPath.section('/', -1)
                       : QStringLiteral("app:") + app;
}
QString shortcutApprovalId(const QString &identity) {
  return QUuid::createUuidV5(approvalNamespace, identity.toUtf8())
      .toString(QUuid::WithoutBraces);
}
ShortcutApproval shortcutApproval(const QString &identity, const ShortcutDrafts &requested,
                                  const ShortcutDrafts &chosen) {
  ShortcutApproval approval{identity, {}};
  for (int i = 0; i < requested.size() && i < chosen.size(); ++i)
    approval.shortcuts.append(
        {requested[i].id, requested[i].description, requested[i].key, chosen[i].key});
  return approval;
}
QString encodeShortcutApproval(const ShortcutApproval &approval) {
  QJsonArray rows;
  for (const auto &row : approval.shortcuts)
    rows.append(QJsonObject{{"id", row.id},
                            {"description", row.description},
                            {"preferred", row.preferred.toString(QKeySequence::PortableText)},
                            {"chosen", row.chosen.toString(QKeySequence::PortableText)}});
  return QString::fromUtf8(
      QJsonDocument(QJsonObject{{"version", 1}, {"identity", approval.identity}, {"shortcuts", rows}})
          .toJson(QJsonDocument::Compact));
}
std::optional<ShortcutApproval> decodeShortcutApproval(const QString &json) {
  if (json.size() > maximumRecordBytes)
    return {};
  QJsonParseError error;
  const auto document = QJsonDocument::fromJson(json.toUtf8(), &error);
  if (error.error != QJsonParseError::NoError || !document.isObject())
    return {};
  const auto record = document.object();
  const auto identity = record.value("identity");
  const auto rows = record.value("shortcuts");
  if (record.size() != 3 || record.value("version") != QJsonValue(1) || !identity.isString() ||
      identity.toString().isEmpty() || identity.toString().size() > 300 || !rows.isArray() ||
      rows.toArray().size() > 32)
    return {};
  ShortcutApproval approval{identity.toString(), {}};
  QSet<QString> ids;
  for (const auto &value : rows.toArray()) {
    const auto row = value.toObject();
    const auto id = row.value("id"), description = row.value("description");
    const auto preferred = portableKey(row.value("preferred"));
    const auto chosen = portableKey(row.value("chosen"));
    if (!value.isObject() || row.size() != 4 || !id.isString() || id.toString().isEmpty() ||
        id.toString().size() > 128 || id.toString().contains(QChar(0x1f)) ||
        ids.contains(id.toString()) || !description.isString() ||
        description.toString().isEmpty() || description.toString().size() > 512 || !preferred ||
        !chosen)
      return {};
    ids.insert(id.toString());
    approval.shortcuts.append({id.toString(), description.toString(), *preferred, *chosen});
  }
  return approval;
}
std::optional<ShortcutDrafts> rememberedSelection(const ShortcutDrafts &requested,
                                                  const ShortcutApproval &approval) {
  if (requested.isEmpty() || requested.size() != approval.shortcuts.size())
    return {};
  ShortcutDrafts selected;
  for (const auto &draft : requested) {
    const auto *row = rememberedFor(draft, approval);
    if (!row)
      return {};
    selected.append({draft.id, draft.description, row->chosen});
  }
  return selected;
}
ShortcutDrafts prefilledDrafts(const ShortcutDrafts &drafts, const ShortcutDrafts &requested,
                               const ShortcutApproval &approval) {
  ShortcutDrafts result = drafts;
  for (int i = 0; i < result.size() && i < requested.size(); ++i)
    if (const auto *row = rememberedFor(requested[i], approval))
      result[i].key = row->chosen;
  return result;
}
} // namespace QindaQt::Services::Portal

// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "shortcut_wire.h"
#include <QKeySequence>
#include <QList>
#include <QString>
#include <optional>
namespace QindaQt::Services::Portal {
// AGENT-CONTRACT (ADR-0446): remembered GlobalShortcuts approvals live in the
// frontend's PermissionStore under this table. Writer: the portal resident
// (ShortcutApprovalStore). Readers: the resident and Settings > Portal
// permissions (src/apps/settings/portal_permissions), which lists and
// deletes rows. Row id = shortcutApprovalId(identity) (a UUID); permissions =
// exactly {app: ["yes"]}; data = a variant string holding the JSON record
// encoded below. Changing the table, id rule or record breaks Settings
// revocation and forgets every user's approval.
inline constexpr auto kShortcutApprovalTable = "qindaqt-global-shortcuts";
// New rows stop being remembered past this bound (an app using a fresh host
// token per run would otherwise grow the table without limit). Settings
// refuses listings above 512 rows across all tables.
inline constexpr int kShortcutApprovalLimit = 64;
struct RememberedShortcut {
    QString id, description;
    QKeySequence preferred; // the trigger the application asked for
    QKeySequence chosen;    // what the user allowed; empty = unassigned
};
struct ShortcutApproval {
    QString identity;
    QList<RememberedShortcut> shortcuts;
};
// Stable per application, never per bus connection. A sandboxed or registered
// app is its app id; a host app (empty id) is its session_handle_token, the
// only caller-chosen name that survives a restart (Gabbee pins it for this).
// Pure; sessionPath must already be a validated portal session path.
QString shortcutApprovalIdentity(const QString &app, const QString &sessionPath);
// Name-based UUID (v5) of the identity, so a lookup needs no table scan.
QString shortcutApprovalId(const QString &identity);
// Pairs the drafts the app requested with the drafts the user selected. Both
// lists carry the same ids in the same order (shortcutSelection guarantees it).
ShortcutApproval shortcutApproval(const QString &identity, const ShortcutDrafts &requested,
                                  const ShortcutDrafts &chosen);
QString encodeShortcutApproval(const ShortcutApproval &);
// Strict and bounded: anything malformed, oversized or foreign is nullopt and
// simply reads as "not remembered" (the user is asked again).
std::optional<ShortcutApproval> decodeShortcutApproval(const QString &json);
// The same set, and only the same set, binds without asking: same size and,
// for every requested id, the same description and preferred trigger. The
// result follows the requested order and carries the remembered choices.
std::optional<ShortcutDrafts> rememberedSelection(const ShortcutDrafts &requested,
                                                  const ShortcutApproval &);
// For a changed set: rows that did not change start from the remembered
// choice in the editor; new or changed rows keep the given draft key.
ShortcutDrafts prefilledDrafts(const ShortcutDrafts &drafts, const ShortcutDrafts &requested,
                               const ShortcutApproval &);
}

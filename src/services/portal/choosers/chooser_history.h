// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QString>
#include <QStringList>
// Bounded back/forward list of visited folders for the file chooser.
// Pure value logic: no filesystem access and no Qt Widgets, so it is unit
// tested in isolation. Entries are whatever canonical folder strings the
// dialog passes in; the dialog re-validates them through navigate() on use.
// Ownership/threading: plain value type, GUI thread only.
class ChooserHistory final {
public:
    static constexpr int maximumEntries = 64;
    // Records a user-initiated visit. Drops the forward list, ignores a
    // repeat of the current entry and evicts the oldest entry at the bound.
    void visit(const QString &folder);
    bool canGoBack() const { return m_index > 0; }
    bool canGoForward() const { return m_index + 1 < m_entries.size(); }
    // Move the cursor and return the entry to open, or an empty string when
    // there is nowhere to go. The caller must not call visit() for it.
    QString back();
    QString forward();
    QString current() const { return m_index >= 0 ? m_entries.at(m_index) : QString{}; }
    // Removes a folder that turned out to be unreachable so Back/Forward do
    // not get stuck on it; the cursor stays on a surviving entry.
    void forget(const QString &folder);
    int size() const { return int(m_entries.size()); }
private:
    QStringList m_entries;
    int m_index = -1;
};

// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_history.h"
void ChooserHistory::visit(const QString &folder) {
    if (folder.isEmpty() || (m_index >= 0 && m_entries.at(m_index) == folder)) return;
    while (m_entries.size() > m_index + 1) m_entries.removeLast();
    m_entries.append(folder);
    if (m_entries.size() > maximumEntries) m_entries.removeFirst();
    m_index = int(m_entries.size()) - 1;
}
QString ChooserHistory::back() { return canGoBack() ? m_entries.at(--m_index) : QString{}; }
QString ChooserHistory::forward() { return canGoForward() ? m_entries.at(++m_index) : QString{}; }
void ChooserHistory::forget(const QString &folder) {
    for (int i = int(m_entries.size()) - 1; i >= 0; --i) {
        if (m_entries.at(i) != folder) continue;
        m_entries.removeAt(i);
        if (i < m_index || (i == m_index && m_index >= m_entries.size())) --m_index;
    }
    if (m_entries.isEmpty()) m_index = -1;
    else if (m_index < 0) m_index = 0;
}

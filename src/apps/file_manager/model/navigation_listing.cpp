// SPDX-License-Identifier: GPL-3.0-or-later
// NavigationController's local listing: reading a folder (on LocalListingWorker
// when the lister allows it, ADR-0451) and projecting it through the hidden,
// name-filter and sort rules. Split from navigation_controller.cpp to keep
// that file under the source-size budget.
#include "navigation_controller.h"
#include "entry_presentation.h"

#include <QDate>

namespace QindaQt::Apps::FileManager {

void NavigationController::reload(bool resetFilter) {
  if (m_mediaLocationRevoked) return;
  const bool filterChanged = resetFilter && !m_nameFilter.isEmpty();
  if (filterChanged) {
    m_nameFilter.clear();
  }
  m_guestActive = false;
  m_guestStatusText.clear();
  ++m_listingGeneration;
  const QString path = m_history.currentPath();
  std::optional<ListingResult> result;
  if (m_lister->listsOffThread(path)) {
    result = m_localListing.start(m_lister, m_listingGeneration, path);
  } else {
    m_localListing.cancel();
    result = m_lister->list(path);
  }
  if (result) {
    m_pendingLocalGeneration = 0;
    applyLocalListing(*result);
  } else {
    // Still reading (a cold disk, a waking drive, a slow mount): the window
    // stays responsive and onLocalListingReady() applies the rows.
    m_pendingLocalGeneration = m_listingGeneration;
    // AGENT-GUARD: rows never outlive their folder. Only a refresh of the
    // folder they came from may keep showing them while it re-reads.
    if (path != m_listedPath) {
      m_status = NavigationStatus::Loading;
      m_statusMessage.clear();
      m_truncated = false;
      m_listedEntries.clear();
      m_listedPath.clear();
      rebuildVisibleEntries();
    }
  }
  if (filterChanged) {
    emit presentationChanged();
  }
  emit entriesChanged();
}

void NavigationController::applyLocalListing(const ListingResult &result) {
  m_status = NavigationPresentation::statusFor(result);
  m_truncated = result.ok() && result.truncated;
  m_listedEntries = result.ok() ? result.entries : QVector<DirectoryEntry>{};
  m_listedPath = result.ok() ? m_history.currentPath() : QString();
  rebuildVisibleEntries();
  if (!result.ok()) {
    m_statusMessage = result.diagnostic;
  }
}

void NavigationController::onLocalListingReady(quint64 generation, const QString &path,
                                               const ListingResult &result) {
  // Fencing, as for remote listings: any later navigation, refresh, guest
  // listing, remote entry or media revocation bumped the generation.
  if (generation == 0 || generation != m_pendingLocalGeneration ||
      generation != m_listingGeneration || m_remoteActive || m_mediaLocationRevoked ||
      path != m_history.currentPath()) {
    return;
  }
  m_pendingLocalGeneration = 0;
  applyLocalListing(result);
  emit entriesChanged();
}

void NavigationController::rebuildVisibleEntries() {
  ++m_entriesRevision;
  m_entries.clear();
  m_entries.reserve(m_listedEntries.size());
  m_hiddenFilteredCount = 0;
  for (const auto &entry : m_listedEntries) {
    if (!m_showHidden && entry.isHidden) {
      ++m_hiddenFilteredCount;
      continue;
    }
    if (!m_nameFilter.isEmpty() &&
        !entry.name.contains(m_nameFilter, Qt::CaseInsensitive)) {
      continue;
    }
    m_entries.append(entry);
  }
  sortListing(m_entries, m_order, QDate::currentDate());
  // AGENT-GUARD: Presentation-only changes must retain a failed listing's
  // diagnostic. No matches is a Ready projection, never an empty directory.
  if (m_status != NavigationStatus::Ready && m_status != NavigationStatus::Empty) {
    return;
  }
  if (m_guestActive) {
    // Guest (search-result) listings carry their producer's status text; the
    // hidden/name-filter/sort projection above still applies unchanged.
    m_statusMessage = m_guestStatusText;
    return;
  }
  m_statusMessage = EntryPresentation::listingNotices(
      !m_nameFilter.isEmpty() && m_status == NavigationStatus::Ready, m_entries.size(),
      m_truncated, m_listedEntries.size(), m_hiddenFilteredCount);
}

} // namespace QindaQt::Apps::FileManager

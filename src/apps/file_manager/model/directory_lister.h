// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "file_manager_types.h"

#include <memory>

namespace QindaQt::Apps::FileManager {

// AGENT-CONTRACT: An implementation performs bounded synchronous local I/O
// only and is safe to call from the GUI thread for one directory at a time.
// It never displays UI, mutates navigation state, or resolves a network,
// mount, or portal location; those remain later slices. A failure returns a
// typed ListingError plus a diagnostic string instead of throwing or blocking
// indefinitely.
class DirectoryLister {
public:
  virtual ~DirectoryLister() = default;

  [[nodiscard]] virtual ListingResult list(const QString &absolutePath) const = 0;

  // AGENT-CONTRACT (ADR-0451): true only when list(absolutePath) touches no
  // QObject, GUI or other thread-affine state, so NavigationController may
  // run it on a worker thread (LocalListingWorker) while the GUI thread keeps
  // using this lister. The default keeps every other lister -- fakes, the
  // Applications place's catalog scan -- on the calling thread.
  [[nodiscard]] virtual bool listsOffThread(const QString &absolutePath) const {
    static_cast<void>(absolutePath);
    return false;
  }
};

using DirectoryListerPtr = std::unique_ptr<DirectoryLister>;

} // namespace QindaQt::Apps::FileManager

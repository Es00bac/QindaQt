# ADR-0451: Read local folders off the GUI thread and copy listings into QML once

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** File Manager
- **Supersedes:** None
- **Superseded by:** None

## Context

The owner reported that opening a folder in the
[File Manager](../apps/file-manager.md) sometimes took seconds. Measuring the
production model and `Main.qml` offscreen on the desktop workstation
(`qindaqt_file_manager_folder_open_bench`) found four causes, all on the GUI
thread:

1. **A live QML sequence reference.** `NavigationController.entries` is a
   `QVariantList` property. `EntrySelection` kept the value QML handed it, which
   is a live reference to the property, not a copy: every element read
   converted a 27-field `QVariantMap` again, and the first read after any
   `entriesChanged` re-marshalled the whole folder in C++. `EntrySelection` also
   re-read the listing on `navigationChanged`, so each click marshalled it at
   least twice.
2. **MIME glob matching per row.** Each row's icon name came from
   `QMimeDatabase::mimeTypeForFile(name, MatchExtension)`, about 0.1 ms for a
   name without an extension, twice per row (icon and preview URL), on every
   marshal.
3. **Synchronous local reads.** `LocalDirectoryLister::list()` ran on the GUI
   thread. A warm folder reads quickly, but a cold disk, a waking drive or a
   slow mount blocked the whole window.
4. **Re-reading the folders above.** The Columns view rebuilt every ancestor
   column on each move, and each column re-read its whole folder through
   `ColumnListing`. Under a large parent such as `/tmp` this cost hundreds of
   milliseconds per click. The Explorer folder tree did the same for every open
   branch.

Measured on qinda before this change: a 315-entry folder took 97-149 ms to
open, a 3,150-entry folder about 710 ms, `/usr/bin` (3,202 entries) about
1.45 s, and a tiny folder six levels deep took 72 ms in Columns.

We considered and rejected these alternatives:

- Replacing the JavaScript-array model with a `QAbstractListModel` that inserts
  rows in batches. It is the long-term route for incremental filling, but every
  view, the selection, and the probes read rows as JavaScript objects. That
  change is a separate slice.
- Making every local listing asynchronous. It would add a Loading flash to
  folders that read in microseconds, and it breaks the synchronous
  navigate-then-select callers.
- Sniffing MIME types by content. That makes the per-row cost worse.

## Decision

1. **Off-thread local reads with a short synchronous budget.**
   `DirectoryLister` gains `listsOffThread(path)`, which defaults to false.
   `LocalDirectoryLister` returns true. The Applications and Recents decorators
   return false for their own places and forward every other path.
   `NavigationController` reads such a folder through `LocalListingWorker`. The
   worker lists the folder on a pool thread, then resolves every row's icon
   name there too. The GUI thread waits up to 50 ms, counted from when the pool
   picks the job up. A result inside that budget is applied in the same call,
   just as before. Otherwise the controller sets `listingPending` and publishes
   Loading: an empty listing for a new folder, or the current rows for a
   refresh of the same folder. It applies the rows when they arrive, fenced by
   listing generation and location. Shared-ownership state means a read stuck
   in the kernel never touches a destroyed window.
2. **Memoized icon names.** `entryIconName()` memoizes the name-to-icon result
   in a bounded, mutex-guarded table that both the GUI and worker threads use.
3. **One marshal per change.** `NavigationController::entries()` caches its
   `QVariantList`, keyed by an entries revision, the listing generation and
   today's date.
4. **One JavaScript copy per change.** `EntrySelection` copies the listing into
   a plain JavaScript array by index, and reads each row exactly once. It
   re-reads only on `entriesChanged`; `navigationChanged` only clears the
   previous folder's selection. Hidden views hold an empty model.
5. **Cached glimpses.** `ColumnListing` caches each folder's rows and validates
   them against the folder's stat stamp (device, inode, mtime and ctime). It
   reads changed or unknown folders on a private pool with a 20 ms synchronous
   budget. It re-reads answers older than 5 s in the background, and bumps
   `revision` only when an answer changes. The Columns view diffs its ancestor
   columns through a `ListModel` instead of rebuilding them.

## Consequences

- Measured on qinda after this change (offscreen, warm cache, Icons view): the
  315-entry folder opens in 41-87 ms, 3,150 entries in about 155 ms, `/usr/bin`
  in 126-139 ms and `/usr/lib64` (4,487) in 190-200 ms, with the GUI blocked
  about 53 ms. The tiny Columns move takes 9 ms. A read that outlasts the
  budget never blocks input.
- `listingPending` is a new public property. Callers that navigate and then
  select by name (Show in folder, Applications' Show in Folder) finish their
  selection on the `entriesChanged` that ends the pending read.
- A child's changed size or date does not move its folder's stamp. A size- or
  date-ordered glimpse column can therefore lag until its background re-read,
  which happens within one read after 5 s. The browsed folder is always read
  fresh.
- Opening a folder still copies all of its rows into JavaScript on the GUI
  thread. That costs about 100 ms for 3,000 rows on qinda, before any delegate
  is created. Showing the first screenful before the rest needs the batched
  list model rejected above.
- Regression tests count work instead of timing it: worker reads off the GUI
  thread, MIME matches during the marshal, marshals and reads per listing
  change in every view, Columns cache reads, and generation fencing
  (`qindaqt.file-manager-listing-latency`, `qindaqt.file-manager-views-ui`).

## Revisit when

- Folders of tens of thousands of entries become a common case. Move to a
  batched `QAbstractListModel` with incremental inserts at that point.
- Qt changes how `QVariantList` properties reach QML, for example by
  converting them eagerly. The copy may then become redundant, but must not be
  replaced by holding the property again.

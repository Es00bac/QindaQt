# ADR-0450: Show File Manager bookmarks in the portal file chooser

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Portal choosers, File Manager
- **Supersedes:** None
- **Superseded by:** None

## Context

The native [file chooser](../reference/portal-choosers.md#file-chooser-navigation-places-and-preview)
had no way to reach common folders: no Home, no parent, no places. Users expect
the folders they bookmarked in File Manager to appear there. File Manager
persists them as `bookmarks-v1.json` in its state directory
([ADR-0090](0090-keep-file-manager-bookmarks-app-local.md); schema owned by
`BookmarksStore`). [Module boundaries](../architecture/module-boundaries.md)
forbid the portal helper from reading another module's private headers or
storage. Alternatives considered: parsing the JSON in the chooser (a second
schema that would drift and skip the symlink-refusing, size-capped read); a
D-Bus query to the running File Manager (an unavailable-app failure mode and a
new process boundary for a read of 64 KiB); exporting the whole File Manager
support library (reaches every private model).

## Decision

1. File Manager exposes `public/bookmarks_reader.h`: `readBookmarks(stateDirectory)`
   and `bookmarksStateDirectory()`, built as the static library
   `QindaQt::FileManagerBookmarksReader`. The library compiles `BookmarksStore`
   and `StateFile` privately and exports only `public/`, so the chooser gets
   the store's exact validation, 64 KiB and 128-entry caps and
   symlink-refusing traversal without seeing a private header.
2. The reader is read-only and all-or-nothing: any failure yields an empty list.
   The chooser lists the entries (existing directories only) after the standard
   folders and before GTK bookmarks.
3. The chooser also reads `~/.config/gtk-3.0/bookmarks` (`file://` entries
   only, at most 64 KiB and 256 lines) as a fallback, deduplicated against
   everything already listed.

## Consequences

- The schema stays single-owner; a schema change in File Manager is picked up
  by the chooser at the same commit, and `AGENT-CONTRACT` comments on both
  sides name each other.
- The chooser gains a build dependency on one small File Manager library but
  no runtime dependency on File Manager running.
- Bookmarks are read when a dialog opens; a bookmark added while a chooser is
  open appears in the next one.
- Tests: `qindaqt.file-manager-bookmarks-reader` and
  `qindaqt.portal-chooser-places`.

## Revisit when

File Manager moves bookmarks into Settings1 or another shared service, or a
second consumer needs live bookmark change notifications.

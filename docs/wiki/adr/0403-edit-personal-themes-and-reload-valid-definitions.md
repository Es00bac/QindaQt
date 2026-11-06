# ADR-0403: Edit personal themes and reload valid definitions

- Status: Accepted
- Date: 2026-10-17

## Context

Appearance selects installed data and refines window/container chrome, icons
and fonts, but editing a theme requires hand-written JSON and restarts. The
application controller compares only identifiers, so a changed definition
under the same identifier never reaches the desktop consistently. User copies
must not become software installation or overwrite packaged originals.

## Decision

ThemeWorkbench is a GUI-thread editor of one bounded, loader-valid personal
copy. It reads an installed source, gives the copy a fresh personal identifier,
and offers palette, material, radius, motion and complete JSON editing. Invalid
changes retain its prior valid draft. Saves use QSaveFile without direct-write
fallback, refuse a symbolic-link destination, and require parsed exact readback.
Only the injected personal data directory is writable. These files are user
appearance configuration; packaged themes and executables remain Portage owned.

Saving a definition and applying a desktop selection are separate operations.
The Settings composition refreshes the catalog and selects the new copy in the
existing Appearance draft. Apply still uses the existing confirmed Settings1
flow. Saving a copy that is already active updates its definition live; the
editor states this. Original light/dark twin references are removed from a
personal variant, preventing an edited copy from silently selecting its source
twin. Window/container decoration choices and title shapes stay independent.

Themes owns an event-driven directory watcher and LiveThemeCatalog. Roots are
explicit and high-to-low precedence, bounded to 16 roots and 256 JSON files.
Missing directories are watched through an existing ancestor; file and directory
notifications coalesce for 120 ms and watches reattach after atomic replacement.
No rendering loop polls the filesystem. Runtime malformed definitions retain
the complete last good catalog and publish an error. Initial startup can skip
a malformed override while retaining valid installed themes.

The application controller resolves cached validated definitions, compares the
complete effective theme after font/icon overrides, and republishes same-id
changes without palette feedback loops. Shell catalog publication preserves
the selected id, re-evaluates confirmed preferences, and updates existing
surfaces. Settings replaces its preview catalog without saving its draft.

## Consequences and verification

Live theme edits affect the shared QST/Qt palette consumers; this does not
create a new toolkit style or claim every third-party application follows it.
The existing decoration documents can override frame materials; the editor
explains that precedence. Personal copies are data, never QML code or saver
packages. Trusted saver extension admission remains separate.

Focused gates cover missing-root discovery, atomic same-id replacement,
precedence, malformed-generation retention, source preservation, field bounds,
identifier and symlink refusal, verified saves, and real editor QML. App
appearance tests cover same-id repaint and retained malformed edits. These
candidate gates do not establish installed or nested-compositor qualification.

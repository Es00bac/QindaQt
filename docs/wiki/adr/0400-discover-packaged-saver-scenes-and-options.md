# ADR-0400: Discover packaged screensaver scenes and options

Status: Accepted; candidate implementation, release gates pending.

Date: 2026-10-17

## Context and decision

The native greeter previously mapped exactly two tokens to compiled QML. Settings
also mirrored a wallpaper file that the native greeter never read. Adding a
lock-capable saver therefore required several unrelated edits.

Discover schema-1 manifests under system `qindaqt/screensavers/<id>/manifest.json`.
The manifest and entry QML must resolve to regular root-managed files under the
package directory; every canonical parent must be root-owned and not writable
by other users. Production never scans a user-writable saver root. A saved
identifier cannot become a path, executable, argument list or QML import root.
Legacy desktop-entry discovery remains compatible.

The fixed common runner owns unlocked output windows. The native locker draws
the same passive scene beneath its unchanged authentication UI. Both use the
same Settings1 selection and declared primitive options; production Settings
performs no legacy wallpaper mirror. Keep the legacy store only for explicit
KScreenLocker consumers and its regression fixtures.

The common host owns required telemetry above the scene; the two new savers
require it and expose no disable option. One process owns sampling and timing
for all outputs. Animation responds to actual frame swaps, has a configured
rate cap and honors reduced motion. New package code is trusted system code,
not a sandbox for arbitrary user QML. Root-managed packaging and code review
remain necessary for every imported component and asset.

This amends ADR-0216/0226 for the native host. Manifest parsing is bounded to
64 KiB, 24 option rows and 128 packages per root. Options are limited to booleans,
bounded numbers/integers and enumerated strings. They contain no code or paths.

See [Screensaver runtime](../architecture/screensaver-runtime.md). The anime's
animation acceptance is separate from a passing host or attractive still art.

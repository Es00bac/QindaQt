# Screensaver and Settings truth fixes installed on both hosts

- Verified: 2026-11-24T01:20:59-07:00
- Authority: direct user instruction to install the fixes on both machines.
- Installed atom: `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r64` (signed binary build 1).
- Fix source: hub main `735d1af25` — Restore confirmed Settings selector values and drop the stranded screensaver key.
- Package branch: `package/screensaver-settings-r64` = `f2f480150a1534810e7e82a32dac182023ac5e61`, joining hub main `735d1af25` with `package/kinetica-r63` (`f518c28a2`).
- Overlay: hub `master` `dccebc9` (r64 ebuild + Manifest), synced to `/var/db/repos/qindaqt` on both hosts.
- Archive: `qindaqt-desktop-0.1.0_pre20261002-r64.tar.gz`, 408,156,220 bytes, SHA-256 `54c7b2a8df2aa190e7f48c4607ba70b07b1aad2045ca349cce1e67f75201a21b`.
- Package: `qindaqt-desktop-0.1.0_pre20261002-r64-1.gpkg.tar`, 142,602,240 bytes, SHA-256 `e79e15537c84f899d510bed54bcd55393619c6dd93f52d944b14f475fb645096`.

## Delivered scope

- Settings ComboBoxes restore their confirmed `currentIndex` binding after a refused or conflicted write in the screensaver, power, login-screen, default-applications and input routes.
- `power.idle.screensaverMinutes` is removed from schema-v2; the saver reads `power.screensaverMinutes`.
- Regression tests cover the screensaver lock timeout and the power timeout/grace rows; each fails without the QML change.

## Verification

- Build on `qinda`: `sudo emerge --oneshot --buildpkgonly --usepkg=n --getbinpkg=n '=...r64'`, exit 0.
- Install on `qinda`: `sudo emerge --oneshot --usepkgonly --getbinpkg=y '=...r64'`, exit 0.
- Install on `qinda-top`: `sudo emerge --oneshot --usepkgonly --getbinpkg=y '=...r64'`, exit 0 (fetched from `http://desktop.tail0000.ts.net:8090`).
- Installed hashes match on both hosts: `qindaqt-settings` `1e8fe988b73f9202a8aaa77e7a6f9455b7e7f542c79377f080e4abf1a3ed7a1c`, `schema-v2.json` `3ad86646c5b63cb5aae48c439ab4f7a96d8a09682a84867c167156794d121630`, `ScreensaverPage.qml` `2cfd78fb7ef49e215193ee1180b7ed3063680c56f142cf8545ab03b7ef9a5559`.
- Live Settings1 on both hosts: `power.screensaver` and `power.screensaverMinutes` return Applied; `power.idle.screensaverMinutes` returns UnknownKey (status 7).
- Installed-app route probes on both hosts: power, login-screen, default-apps, input and screensaver each produced `QINDAQT_ROUTE_CONSTRUCTED <route> ready`, exit 0.
- The resident `qindaqt-settings-service` was stopped on both hosts and D-Bus started the r64 service on the next probe.

## Remaining boundary

- Compositor and decoration plugins adopt at the next user login; no logout was forced.
- The legacy PowerDevil lid/profile selectors still share the old binding pattern but are inactive in the native composition.
- OPEN-DEFECTS #9 (the private `wl_display` settings crash) remains a lead needing a symbolized live reproduction.
- Physical sleep, lock, display-off and the next-login journey remain unexercised.

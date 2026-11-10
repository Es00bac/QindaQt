# QQ_Term selection, paste and command assistant

- Base `8114162e081cdb5a9f733cb286a516582585154e`.
- Integrated source `95b484c4ce6d7c334096658a5b449b1a9b720885`, QindaQt_Apps
  `master` on the qinda hub and working checkout.
- Source paths `qml/`, `src/app/terminal_*`, `src/app/backend.*`,
  `src/assistant/`, `src/config/settings_store.*`, `src/main.cpp`, `tests/`,
  `CMakeLists.txt`, `README.md`, and `docs/terminal-{assistant,parity}.md`.

## Evidence

- RelWithDebInfo build using configured MAKEOPTS (`-j24 -l24`), exit 0.
- Application CTest 7/7, exit 0, 23.98 s. The six QtTest suites report 57
  passing results and the separate D-Bus launch fixture passes.
- Xvfb clipboard and selection checks 4/4, exit 0. Headless Weston launch and
  command exit smoke, exit 0. Plain English and paste review captures inspected.
- Three matched offscreen runs on qinda. Median 300 updates and 120-cell paints
  changed from 96 ms to 11 ms. Median 50,000-line peak RSS changed from 219,932
  KiB to 206,596 KiB.
- Strict MkDocs and the repository documentation validator pass.
- `terminal_parity_probe` exits 1 with the previously recorded false
  `resizePreservesText` and `softWrapCopy` results.

## Remaining qualification

Live provider authentication and a new Portage release are pending. Provider
fixtures cover the local process and API payload contracts, validated results,
cancellation, and exact PTY text after the user presses Enter. The next recipe
needs Qt Network with TLS for the direct HTTPS routes. Native Wayland clipboard
ownership and live screen readers still need focused checks.
[Terminal wiki](../../../docs/wiki/apps/terminal.md).

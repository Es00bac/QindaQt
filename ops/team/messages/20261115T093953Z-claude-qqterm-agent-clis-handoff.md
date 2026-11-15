# QQ_Term agent CLI support — handoff

Requested by the owner: make QQ_Term work with Claude Code, Codex, Kimi Code
and OpenCode. Worked in this session by Claude on qinda; the product code is in
two sibling repositories, this repository only records the contract.

## Exact sources

- QindaTK `5b6dbe5b812c7b9a2a94c63c39b0f1ba2996de9b` on hub `main` (three
  commits over `7109c8a9`): `src/core/terminal_stream_filter*`,
  `terminal_session_protocol*`, `terminal_session_osc.cpp`,
  `terminal_keyboard*`, `terminal_program_status*`, `terminal_session*`,
  `docs/terminal-session.md`, `docs/decisions.md` (D-363), two test files.
- QindaQt_Apps `215554ed20982ae9419884176376f693ce1d5272` (source) and
  `3ea533e` (0.4.0 recipe, tag `v0.4.0`) on hub `master`: `qml/`,
  `src/app/program_requests.*`, `src/app/terminal_glyphs.*`,
  `src/app/terminal_line.*`, `src/app/terminal_row_model.*`,
  `src/config/settings_store.*`, `tests/tst_terminal_agents.cpp`,
  `docs/agent-clis.md`.
- QindaGentoo `9f5f1a5` on hub `master`: `dev-libs/qindatk-0.1.0-r23`,
  `gui-apps/qqterm-0.4.0`, Manifest row, delivery list.

## Evidence

- QindaTK, RelWithDebInfo, offscreen: `tst_terminal_protocol` 172 passed,
  `tst_terminal_agents` 61 passed, `tst_terminal_modes` 25 passed,
  `tst_terminal_session` 3 passed; three consecutive runs, exit 0.
- QindaQt_Apps: CTest 8/8, ten consecutive runs, exit 0; `terminal_agents`
  has 24 cases. Rebuilt at `3ea533e` against the installed toolkit: 8/8.
- Two independent read-only reviews (one per diff). Confirmed findings fixed
  and tested: replies that echoed request bytes into the program's input, an
  unbounded tokenizer state, a dropped SGR reset, a two-stage tokenizer
  desync, releases sent for keys the program never saw, a wheel path that
  did nothing.
- Installed on qinda through `qinda-sync packages`: `qqterm --version` prints
  0.4.0; `qcheck` 743/743 and 58/58 files; signed binary packages kept.
- Installed engine, headless: Claude Code 2.1.325, Codex 0.169.0, Kimi Code
  2.6.2 and OpenCode 2.3.0 each negotiated kitty keyboard flags, reported
  OSC 7501 status, and showed a two-line prompt after Shift+Enter. Installed
  `qqterm` on headless Weston returned a scripted program's exit status and
  hosted Claude Code for 15 s, ending it on close.
- pkgcheck exits 0 with the findings the earlier revisions already carry.

## Side effects of testing, all reverted

- One nonsense prompt ("first line / second line") reached a nested Claude
  Code session when Ctrl+Enter turned out to submit there. It was closed
  about a second later with no reply and no tool use; its transcript
  `9bb93253-…` remains under `~/.claude/projects/`.
- Killing young Claude Code processes from a harness recorded one
  failed-fullscreen-start strike in `~/.claude.json`. A healthy fullscreen
  launch cleared it; the file has no pending marker, strike or disable flag.
- `opencode2` started its background service twice; both were stopped.
- `kimi` now remembers a scratch directory as trusted.

## Caveats and next action

No person has used it on the live desktop yet; rendering was inspected
offscreen with software rasterisation. Logical-line reflow, `OSC 8`
hyperlinks and grapheme-cluster widths remain open. Running terminals keep
their loaded code: open a new one with `qqterm --new-instance`. qinda-top
adopts both packages at its next `qinda-sync packages`.

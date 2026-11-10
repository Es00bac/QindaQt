# QQ_Term cursor and speed repair claim

- User outcome: the prompt/cursor remains visible from startup, and terminal output stays responsive.
- Implementer: current interactive Codex, no delegation.
- Exact base: QindaQt_Apps 143318671348da89f4354867367e6f4fb2b23d45.
- Isolated branch/worktree: fix/terminal-viewport-performance-20261110 in QindaQt_Apps.worktrees/terminal-viewport-20261110.
- Owned paths: qml/TerminalView.qml, src/app/terminal_line.*, src/app/terminal_row_model.*, focused terminal viewport/render tests, application docs and a new pinned recipe if verification passes. Desktop wiki/board records track the result.
- Acceptance: synthetic private-PTY startup, resize, sustained output and screen-clear geometry; bounded paint/render checks; affected application regressions; Portage delivery using configured MAKEOPTS without overrides.
- Initial evidence: installed qqterm render thread accumulates substantial CPU; perf attachment is denied by the host, so use isolated synthetic render measurements. No user's PTY input or active session state is modified.

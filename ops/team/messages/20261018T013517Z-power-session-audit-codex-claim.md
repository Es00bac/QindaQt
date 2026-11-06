# Power/session settings audit

Owner request: audit power (sleep modes, lid, button), battery, screensaver,
lock and login settings; identify broken behavior and integration improvements.
Base `24b89b00e75dc19c482954729edaa31c88126a45`; isolated branch
`audit/power-session-settings-20261017`, worktree `.cache/power-session-audit-20261017`.
Only audit evidence/report and its documentation/navigation are owned here.
No code or settings change is requested by this audit. No sleep, lock, greeter
restart, power mutation, model delegation or external model worker is used.

Evidence starts with installed r32/r7 and live read-only D-Bus/config/journal
inspection. Distinguish confirmed wiring defects, known platform failures,
intentional limitations and proposed integration. Preserve unrelated work.

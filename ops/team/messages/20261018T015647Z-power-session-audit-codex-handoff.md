# Power/session settings audit handoff

- Time: 2026-10-18T01:56:47Z
- Exact audit candidate: `311e39f36759352e05c09e17c9af4162336ca046`
- Base: `24b89b00e75dc19c482954729edaa31c88126a45`
- Branch: `audit/power-session-settings-20261017`
- Owner: current Codex session; no additional agents, models or reviewers
- Outcome: eleven prioritized source/runtime findings, effective-policy table and staged integration proposal; all repairs remain open
- Report: `docs/wiki/development/power-session-audit-20261017.md`

## Changed paths

- `docs/HANDOFF.md`
- `docs/TASK_LIST.md`
- `docs/wiki/apps/login-screen-settings.md`
- `docs/wiki/apps/power-settings.md`
- `docs/wiki/apps/screensaver-settings.md`
- `docs/wiki/architecture/lock-greeter.md`
- `docs/wiki/architecture/native-session-lock.md`
- `docs/wiki/architecture/power-service.md`
- `docs/wiki/development/power-session-audit-20261017.md`
- `docs/wiki/index.md`
- `mkdocs.yml`
- `ops/team/messages/20261018T013517Z-power-session-audit-codex-claim.md`
- `ops/team/specs/2026-10-17-power-session-audit/automatic-lock-rejection-probe.patch`
- `ops/team/workers/power-session-audit-codex.md`

## Verification

- `QT_QPA_PLATFORM=offscreen build/audit-lock-failure-probe/cmake/lock_failure_probe -txt`: exit 0; 13 QtTest rows (11 behavior cases, init/cleanup), zero failures. Installed r32 libraries plus copied existing fixture; the added observation proves the defective automatic-lock rejection latch rather than a fix.
- `git apply --check ops/team/specs/2026-10-17-power-session-audit/automatic-lock-rejection-probe.patch`: exit 0. Portable observation patch is evidence only; tracked production/test source remains unchanged.
- `mkdocs build --strict --site-dir build/power-session-audit-site`: exit 0, no unresolved fragment links.
- `python3 tools/validate-docs`: exit 0; 574 Markdown documents and navigation.
- `git diff --cached --check`: exit 0 after normalizing empty context lines in the evidence diff.
- Read-only installed policy, bus owners, settings scopes, kernel power/resume/swap, UPower, SDDM and current-boot journal inspected. All four Sleep1 modes advertise availability; the journal confirms 65 short suspend attempts, median return 6.56 seconds, zero actual hibernate operations.

## Boundaries and requested next action

No runtime settings, sleep/hibernate, lock, greeter restart or authentication transition was changed/exercised. Root wake source remains unidentified. Current double critical-battery dispatch is not claimed: UPower owns the action today and the native policy is disabled; the ownership defect is a future cutover risk. Battery telemetry reports normal health. No implementation, new feature completion or independent review is claimed.

Use this audit to prioritize lock rejection recovery, managed sleep protection/deadlines and the repeated-wake fallback before native ownership/settings integration. The user's current request is an audit; no additional implementation queue is claimed. Preserve the report/evidence on the hub audit branch without advancing integration main.

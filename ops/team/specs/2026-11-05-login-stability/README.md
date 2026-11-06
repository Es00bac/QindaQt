# November 5 login and stability round

Owner report (2026-11-05): the dock does not reveal in a new session until an
app is launched; wired and Bluetooth gamepads stop working; dictation hotkeys
stop working sometimes; the shortcut-approval dialog appears at every login;
both hosts should run the newest completed source, and crashed components must
restore themselves.

Base: hub main `f6cd9f7d8`. Integration branch: `integrate/login-stability-20261105`
(worktree `qinda:~/work_SPaC3/container-wm.worktrees/integrate-20261105`).
Worker rules: [worker-rules.md](worker-rules.md).

| Lane | Branch | State |
| --- | --- | --- |
| Dock reveal at login | `fix/dock-login-reveal-20261105` | integrated `f92723957` (ADR-0442) |
| Gamepads stop working | `fix/gamepad-stops-20261105` | integrated `970443162` (merge of `23ef713e8`); root cause is packaging: r46/r47 lack ADR-0428 |
| Delivery-line merge | `integrate/login-stability-20261105` | integrated `8d49574b2`..`cac9fdd9a`: installed line `2e00b187e` joined with main (Harmony savers, lock recovery, sleep rules, title shapes, theme editing kept; main wins backported paths) |
| Dictation shortcuts + login prompt | `fix/dictation-shortcuts-20261105` | integrated `4705d6745` (ADR-0446); Gabbee `6c50876` integrated on Gabbee hub main (needs Gabbee r9) |
| Session self-recovery | `fix/session-self-recovery-20261105` | candidate `53cf2564c` (ADR-0445); follow-up running: bus-loss non-zero exit, hung-shell liveness |
| Release r49 pre-check | `fix/release-r49-20261105` | integrated `f3ed4d587`; main builds (5643 steps) and passes the release contract; fix `ef0b53843` (native lock header install path); follow-up: icon catalog rows. r49 = in-repo template + `cut-package.sh`; keep r45 keyring-activation (or merge `fix/keyring-activation-ownership-20261030`); LINK_{SERVICE,APP,MIRROR}=OFF |
| QindaBorders fake joystick (QindaBorders repo) | `fix/no-joystick-node-20261105` | integrated on QindaBorders hub main `51af86c` (needs a new qindaborders snapshot) |

Delivery: one desktop package r49 pinned to the integrated main (main + the
installed delivery line + the fixes above; building main alone would drop
work both hosts run today), built once on
qinda (binpkg), installed on qinda and qinda-top; laptop also gains the
completed apps qinda already runs (QindaBorders, QindaLink, QindaHear where
appropriate, QindaOffice p20261105, QindaAnime Studio p20261105). Fixes take
effect at the owner's next login; nothing in a live session is restarted.

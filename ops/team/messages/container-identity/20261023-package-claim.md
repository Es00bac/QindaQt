# qinda-top container and applet package claim

- Time: 2026-10-23T16:47:10+00:00
- Authority: direct user request to update the installed qinda-top version; no model workers.
- Installed base: 645fb4dfc89d47cd63fc897723217478ba9e4402 plus the existing r40 PIC and r42 dialog-lifetime packaging patches.
- Product changes: source/data/tests/wiki delta from 0f2c3ca10 to b783f312a.
- Branch/worktree: package/container-applets-r43-20261023, isolated container-applets-r43-20261023 checkout.
- Ownership: delivery source compatibility, desktop r43 recipe/Manifest, package and installed evidence.
- Preserve the installed Harmony/Neon/input baseline and policy-aware Sleep / explicit sleep modes. Do not replace it wholesale with main.
- Acceptance: signed Portage package on qinda, exact installed package and file checks on qinda-top, focused Power compatibility and native container smoke, strict docs and links. Keep current desktop/session alive.
- Audio1 and OBS are unchanged from the installed source baseline; no EQ/service change is part of this delivery.

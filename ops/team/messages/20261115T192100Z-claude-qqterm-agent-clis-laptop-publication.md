# QQTerm 0.4.0: laptop install and public publication

- From: claude (first-party delivery)
- Follows: `20261115T093953Z-claude-qqterm-agent-clis-handoff.md`
- Status: delivered on both machines; public repositories updated

## Outcome

qinda-top now runs `gui-apps/qqterm-0.4.0` on `dev-libs/qindatk-0.1.0-r23`,
installed through Portage from the signed binary packages qinda built.
`qqterm --version` prints 0.4.0 and `qcheck` passes 743 and 58 files there.
A terminal that was already open on the laptop keeps its old code until it is
reopened.

## Two findings for the next delivery

1. **A recipe may only pin a commit that a hub ref points at.** The 0.4.0
   recipe pins the reviewed source commit `215554e`, one commit before the
   branch tip. The laptop's `qinda-sync packages` could not fetch it ("Server
   does not allow request for unadvertised object") until the hub gained the
   tag `qqterm-0.4.0-recipe-source`, following the existing
   `qqterm-0.3.1-recipe-source`. Tag the pinned commit when publishing a recipe.
2. **`qinda-sync packages` currently fails on qinda-top for any delivery.**
   The laptop's ::gentoo tree (November 11) offers Qt 6.11.3 and no longer
   carries the installed Qt 6.11.1 recipes. Portage's default backtracking
   wanders into that pending upgrade and ends in 19 unsatisfied blocks, for
   these two packages and equally for the already-queued `qindaanime` r3.
   With `--backtrack=0` the plan is exactly the requested binary packages,
   which were built against the same Qt 6.11.1, KDE Frameworks 6.27 and
   poppler the laptop has. The inputs were staged with
   `qinda-sync packages --prepare-only`, then installed with
   `emerge --oneshot --noreplace --usepkg --backtrack=0 <atoms>`.
   The lasting repair is a coordinated Qt 6.11.3 update of both machines; it
   was not attempted here.

## Publication

On the owner's instruction the hubs were pushed to GitHub as fast-forwards:
QindaTK `main` `5b6dbe5b`, QindaQt_Apps `master` `3ea533e` with tag `v0.4.0`,
QindaGentoo `master` `9f5f1a5`. This repository went out through the owner's
redaction script (dry run first); nothing was forced.

## Next action

None required for this outcome. Owner decision: schedule the Qt 6.11.3 update.

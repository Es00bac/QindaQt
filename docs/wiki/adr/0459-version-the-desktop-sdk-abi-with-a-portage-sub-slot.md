# ADR-0459: Version the desktop SDK ABI with a Portage sub-slot

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Packaging; design tokens; themes
- **Supersedes:** None
- **Superseded by:** None

## Context

`gui-wm/qindaqt-desktop` installs shared libraries that other packages build
against and call: the `QindaQt.Tokens` QML module library
(`libqindaqt_tokens_qml.so`), `libqindaqt_app_shell.so` and
`libqindaqt_application_window_client.so.1`. Their public headers pass plain
C++ value types across the library boundary, most importantly
`Themes::ThemeSpec` and `DesignTokens::AccessibilityInputs` in
`TokenFacade::publish(const ThemeSpec &, const AccessibilityInputs &, QString *)`.

Desktop r55 ([ADR-0455](0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md))
inserted `QString cornerStyle` between `cornerRadius` and `motionDuration` in
`ThemeSpec`. Every package compiled against the older header kept passing the
old layout, so the library read a pointer where `motionDuration` used to be.
On qinda that made `qindaqt-removable-media` fail the QST-1 metric bounds check
and exit 3 on every start (130 supervised restarts in the first hour), and left
QindaOffice, QindaStudio and QindaWeb, which pass the same struct, in undefined
behaviour. Nothing told Portage those packages had to be rebuilt: the desktop
was `SLOT="0"` and they depended on it with plain `>=` atoms.

## Decision

1. The desktop package carries an explicit ABI sub-slot,
   `SLOT="0/<sdk-abi>"`. `<sdk-abi>` is a small integer that changes only when
   the binary interface of an installed shared library changes: a field added,
   removed, reordered or retyped in a struct or class whose layout is visible
   in an installed public header, a changed function signature, or a removed
   symbol. Adding a new exported function does not change it. The first value
   is `1` and describes the r55 layout.
2. Every package that links one of those libraries depends on the desktop with
   the `:=` slot operator (`>=gui-wm/qindaqt-desktop-<min>:=`), so Portage
   rebuilds it when the sub-slot changes. Packages that only run desktop
   programs or read its data keep plain atoms.
3. Public structs that cross the boundary are append-only in practice: prefer
   a new exported function (as touch mode did, ADR-0193) over a new field. A
   change that must alter a layout bumps `<sdk-abi>` in the same change.
4. A guard test (`DensityTests::frozenLayoutsMatchBase` in
   `tests/design_tokens/tst_density.cpp`) pins `sizeof` and field offsets of
   `ThemeSpec` and `AccessibilityInputs` at the r55 layout. When it fails, the fix is either to restore the
   layout or to bump `<sdk-abi>` deliberately; it is never edited silently.

## Consequences

- A desktop revision that changes the SDK ABI makes `emerge` rebuild
  QindaOffice, QindaWeb, QindaStudio, removable media and any other `:=`
  consumer, instead of leaving them crashing or misrendering.
- Consumers recorded before this ADR have no slot-operator binding in the
  installed package database; they were rebuilt once by hand on 2026-11-15
  (removable media moved to snapshot `0.1.0_p20261115`, built from main
  `7a9117120`).
- Separately packaged consumers built from this repository's own source
  (removable media, System Monitor, QindaLink, Android Applications) must also
  be cut from a commit whose headers match the installed desktop. Since
  [ADR-0460](0460-publish-qst-tokens-from-every-qindatk-first-party-app.md) the
  QindaTK apps among them publish QST tokens and are `:=` consumers too.
- The desktop never pins an exact older consumer in `PDEPEND`; r56 replaced
  r55's `=…removable-media-0.1.0_p20260930-r3` with a `>=` on the rebuilt
  snapshot after review.
- Reviewers of a change to a public header in `src/themes`, `src/design_tokens`
  or `src/app_appearance` check this rule; see
  [Gentoo desktop packaging](../development/gentoo-desktop.md#sdk-abi-sub-slot).

## Revisit when

The shared libraries gain a real SONAME/SOVERSION policy and symbol
versioning, or the cross-package interface moves behind an ABI-stable boundary
(opaque handles or a serialized map) that makes layout changes harmless.

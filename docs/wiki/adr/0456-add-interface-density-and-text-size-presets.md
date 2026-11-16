# ADR-0456: Add interface density, text size presets and the `Tokens.size` group

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Design tokens, Controls, Settings Appearance, App appearance
- **Supersedes:** None
- **Superseded by:** None

Extends [ADR-0193](0193-a-finger-is-the-left-button-and-a-held-finger-the-right.md) (the facade-only state
pattern), [ADR-0206](0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)
(QST-1 revision 1 stays) and the Settings Appearance route.

## Context

The owner reports that text in QindaQt apps is too small to read and that
**Settings → Appearance → Font size** does not fix it. The Tokens-based apps do
follow `fonts.pointSize` × `accessibility.textScale`, but a larger font inside a
control sized by a literal 40 px clips, the Fonts tab is a bare 6 to 36 pt
slider, and nothing lets the owner tune how roomy QindaQt apps look beside the
desktop. Separately, desktop r55 inserted one field into `ThemeSpec` and broke
every separately packaged app (QindaOffice, QindaStudio, QindaWeb, removable
media) that links the shared `libqindaqt_tokens_qml.so`, because the struct
layout is part of their compiled contract.

## Decision

1. **A new `appearance.density` key** (schema v2, domain `appearance`, string,
   default `standard`, allowed `compact`, `standard`, `comfortable`, `spacious`).
   `standard` reproduces today's layout exactly.
2. **Density scales the QST-1 `space` grid** by 0.85, 1.0, 1.15 and 1.3, and
   publishes a new read-only **`Tokens.size`** group: `control` 40,
   `compactControl` 32, `row` 32, `icon` 16, `largeIcon` 24 at standard, each
   multiplied by the density factor and by `max(1, body / 10)` and rounded to a
   whole pixel. Controls therefore grow with the text instead of clipping it,
   and nothing moves at 10 pt and standard.
3. **Controls read `Tokens.size`** with today's literal as the fallback
   (`Button`, `ComboBox`, `TextField`, `TabButton`, `TabBar`, `Switch`,
   `CheckBox`, `Slider`, `TokenSwatch`), so an older Tokens module or an
   unpublished facade changes nothing.
4. **Frozen-layout rule.** `Themes::ThemeSpec`, `DesignTokens::AccessibilityInputs`
   and every other struct or class with a layout visible in a public header of
   `src/design_tokens`, `src/themes` or `src/app_appearance` must not gain,
   lose or reorder fields. Density is carried by new exported functions: free
   functions in `qindaqt/design_tokens/density.h` and
   `TokenFacade::setDensity()`, exactly as touch state is. Private facade
   storage is only ever appended. `tst_density.cpp` pins `sizeof` and field
   offsets of the two structs as they were on `7a9117120`; a failure there means
   the package ABI must be bumped, not that the test should be edited.
5. **Consumers read density on their own client.** Settings1 rejects a whole
   scoped snapshot when any requested key is unknown to the running service, so
   `appearance.density` never joins another consumer's scope.
   `AppAppearance::DensityPreference` owns a purpose-scoped `SettingsClient`
   for `{appearance.density}`; `ApplicationAppearanceController::followDensity`
   (used by the Welcome, OSK, polkit agent and removable-media apps and the Qt
   platform theme binding) and `ShellAppearanceBridge::followDensity` (the
   production shell) adopt it and call `TokenFacade::setDensity`. An older
   Settings1 therefore costs only density, never theme or fonts.
   `ShellPreferenceValues::scopedKeys()` deliberately excludes it.
6. **Settings → Appearance → "Text and size"** offers one-tap presets Small
   10 pt, Standard 11 pt, Large 13 pt, Larger 15 pt and Largest 18 pt (each
   writes `fonts.pointSize`; the 6 to 36 pt slider remains under Fonts), the
   effective size once Accessibility's text scale applies with a button to that
   page, a live body and caption sample, and the density choice. The Settings
   window itself previews the draft density, and its window preview renders the
   title font at `fonts.pointSize` × the confirmed text scale, matching what
   the compositor uses for window titles.

## Consequences

- Every new preference is a draft edit confirmed by Apply, like the rest of the
  route; the Appearance model's own scope gains the density key because the
  route is the editor of that key.
- `Tokens.size` and the scaled `space` apply to apps that call
  `ApplicationAppearanceController::publishTokens` or the shell publisher.
  Packaged apps that publish through `TokenFacade::publish` alone keep standard
  density until they adopt `setDensity`; nothing breaks for them.
- Hard-coded pixel sizes in shell QML and the compositor's window titles are
  outside this change and are handled by the sibling text-wave lanes.
- A future struct change in the frozen headers needs a package ABI bump first.

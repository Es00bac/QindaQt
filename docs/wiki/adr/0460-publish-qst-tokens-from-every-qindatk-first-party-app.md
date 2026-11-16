# ADR-0460: Publish QST tokens from every QindaTK first-party app

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** App appearance (`src/app_appearance`) and the QindaTK first-party apps
- **Supersedes:** None
- **Superseded by:** None

## Context

System Monitor, QindaLink, QindaLutris, Screenshot and Voice instantiate the
QindaTK bridge (`QindaQtTheme {}`), which copies the `QindaQt.Tokens` singleton
into `Tk.Theme`. Nothing in those processes ever published that singleton, so
`Tokens.ready` stayed false, the bridge stayed inert and QindaTK kept its
built-in preset (12 px body, 10 px caption, its own colours). Viewer and
Android Applications used QindaTK with no bridge at all. Result: Settings →
Appearance theme and font, and Accessibility text scale, never reached them.

[ADR-0115](0115-share-appearance-through-qt-platform-theme.md) shares the
palette and font through the Qt platform theme. That path sets `QPalette` and
`QGuiApplication::font()`, which native Qt Widgets and Quick Controls read. QindaTK
controls read `Tk.Theme`, never the application palette or font, so the
platform theme alone cannot reach them. The Tokens singleton is the only
input QindaTK's bridge consumes.

## Decision

Every QindaTK-based first-party application composes one
`AppAppearance::ApplicationTokenSession` in `main()` right after its
`QQmlApplicationEngine` exists and before QML loads. The session owns a
scoped `SettingsClient` (own purpose, ten schema-v2 keys: theme, colour
scheme, icon theme, font families, point size, text scale, high contrast,
reduced motion, reduced transparency), an `ApplicationAppearanceController`,
and publishes into that engine's Tokens singleton at start and on every
`appearanceChanged`. Its root QML instantiates `QindaQtTheme {}`.

The session never blocks startup, never writes settings, keeps the last
published tokens when Settings1 disappears, and records an error instead of
failing when the Tokens module is absent. It lives in its own static library
(`QindaQt::AppTokenSession`) so `qindaqt_app_appearance` keeps its link surface
and no public header in `design_tokens`, `themes` or `app_appearance` changes
layout.

## Consequences

- Theme, font family, font size and text scale now reach these apps; the
  bridge maps QST `type` points to pixels, so text and QindaTK's text-sized
  containers grow together.
- The apps link `libqindaqt_tokens_qml` and need the `QindaQt/Tokens` RPATH
  entry; separately packaged apps must ship or depend on that library.
- A new key may join the session's scope only if it already exists in
  `data/settings/schema-v2.json`; a snapshot with an unknown key is rejected
  whole. A test pins the key list against the schema.
- Removable Media keeps its own publisher because it also sets the
  application palette and font.

## Revisit when

QindaTK reads the application font natively, or the Tokens module gains a
facade that self-publishes from Settings1.

# ADR-0461: QindaTK text follows the platform theme font

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Qt platform theme (`src/platform/qt_theme`) and QindaTK (`dev-libs/qindatk`)
- **Supersedes:** None
- **Superseded by:** None

## Context

[ADR-0460](0460-publish-qst-tokens-from-every-qindatk-first-party-app.md) made
text size reach a QindaTK application only when that application composes an
`ApplicationTokenSession` and instantiates the QindaTK bridge. Seven
applications built from this repository do, and as installed in r56 even
those published nothing: the session waited on a component that never
finished loading (repaired in `6a4a8661b`). About twenty others on the
installed desktop do not, among them QQTerm, QindaArchive, QindaCode,
QindaFirewall, QindaPortage, QindaSDR, QindaStream, QindaLlamaWatch and QQMPV.
With the font at 13 pt they kept QindaTK's built-in 12 px
body, 10 px caption and 9 px micro text. A probe in the live r56 session
showed the application font at Manrope 13 pt and `Tk.Theme.font.body` at 12.

Wiring each application to the token publisher repairs one application at a
time and leaves every new QindaTK application unreadable by default.

## Decision

The Qt platform theme's application font is the contract for text size and
family. `nativeAppearance()` already builds it from `fonts.family`,
`fonts.pointSize` times `accessibility.textScale`, and `fonts.monospaceFamily`,
and republishes it with `QWindowSystemInterface::handleThemeChange()`.

QindaTK (0.1.0-r24, its decision D-364) sizes `Tk.Theme.font` from
`QGuiApplication::font()`: `body` is that font's logical pixel size, the rest
of the ramp keeps its proportions, text-bearing rows grow with it, and a
family the theme chose itself follows the desktop's general and fixed-pitch
fonts. It applies to every process that loads QindaTK, with no code in the
application.

The token session stays. It is still the only path for colours, radius,
motion and interface density. A ramp adopted from QST tokens already carries
the desktop size, so QindaTK does not scale it a second time, and bridged and
unbridged applications show the same body size.

## Consequences

- An application that uses QindaTK follows Settings' font size, text scale
  and families whether or not it knows about QindaQt. A running application
  follows a change without a restart.
- The platform theme font is now load-bearing for QindaTK. It must keep
  carrying point size times text scale, and a font-only change must keep
  raising a theme change.
- Unbridged applications still paint QindaTK's own colours; theme colours
  need the token session.
- Literal `font.pixelSize` values in application QML follow nothing.
  QindaStudio has about 290 of them.
- Headless platforms (`offscreen`, `minimal`) keep QindaTK's preset ramp, so
  focused tests and image grabs do not depend on the host's settings.
  `QINDATK_SYSTEM_TEXT=1` forces following there.

## Revisit when

The Tokens module gains a facade that self-publishes from Settings1, so that
colours can reach unbridged applications the same way.

# Shared native Qt appearance

QindaQt's `qindaqt` platform theme makes the selected Qinda theme, interface font,
monospace font and icon theme available through Qt's standard application APIs.
Ordinary Qt Widgets and Qt Quick Controls use the built-in Fusion style. The
source remains the existing QindaQt theme JSON and confirmed Settings1
preferences; no KDE configuration or alternative theme format is involved.
[ADR-0115](../adr/0115-share-appearance-through-qt-platform-theme.md) records the
additive platform boundary. Existing first-party skins, layouts and application
chrome are unchanged.

## Ownership and updates

`src/platform/qt_theme/native_palette.*` projects the public immutable QST value
into a complete active/inactive/disabled `QPalette` and interface/fixed `QFont`.
Window, base, text, highlight, tooltip, placeholder and disabled roles come from
those same semantic values. The projection is thread-neutral, owns its results,
and rejects invalid input without partial replacement.

The private QPA plugin is owned by QApplication on its GUI thread. It loads the
installed dark fallback before palette discovery, then constructs the public
Settings1 transport/client and AppAppearance observer on the first event-loop
turn. This avoids asking for style hints while QApplication itself is still
constructing. Subscription and failure policy remain in the existing
[AppAppearance boundary](../adr/0080-resolve-first-party-appearance-from-settings.md):
confirmed preferences replace one complete value; missing services, owner loss
and invalid values preserve the last valid appearance. No writes, file polling,
settings-store access or synchronous startup wait are added.

After palette/font/icon changes, the plugin issues Qt's ordinary theme-change
notification. Standard Widgets and Quick Controls can update live. An application
that explicitly sets a palette, font or style retains Qt's normal override
behavior; this adapter cannot force an unrelated custom UI to follow defaults.

## Session and platform boundary

The launcher defaults `QT_QPA_PLATFORMTHEME` to `qindaqt` and
`QT_QUICK_CONTROLS_STYLE` to `Fusion` only if each variable is absent. Explicit
user choices, including `QT_STYLE_OVERRIDE`, are preserved. The session's D-Bus
and systemd activation environment carries these values so launched applications
and activated services agree. Empty optional overrides clear stale user-manager
values inherited from another desktop.

Only the adapter links `Qt6::GuiPrivate`. Matching Qt development headers and a
rebuild for each Qt ABI change are required. The module installs below Qt's
`plugins/platformthemes` directory; palette projection itself uses only public
Qt and QindaQt values. The plugin asks Qt's platform integration directly for its
generic base theme and delegates tray/menu/dialog services to it. It does not
recursively discover another appearance plugin and does not implement those
platform protocols.

The one decision the plugin keeps is whether a `QMenuBar` gets a D-Bus platform
menubar ([ADR-0130](../adr/0130-window-attached-menus-without-a-global-menu.md)).
At each menubar creation it asks the bus daemon whether
`com.canonical.AppMenu.Registrar` has an owner; the shell owns that name only
while its layout hosts a global-menu applet. With an owner the generic theme
creates Qt's D-Bus menubar and the `QMenuBar` hides itself; without one the
plugin returns no platform menubar and the `QMenuBar` stays in its window. Qt's
generic theme caches its own registrar answer for the process and does not
export its D-Bus menubar, so the plugin consults it only after a positive live
check. A menubar keeps its mode until the application recreates it or restarts.

Existing [Settings portal](portal-service.md) scheme/accent/contrast exports
remain available to other toolkits. The QPA adapter supplements that standard
portal with the full palette/font contract required by Qt applications.

## QindaTK consumers

QindaTK controls read `Tk.Theme`, never the application palette.

**Text.** From `dev-libs/qindatk-0.1.0-r24`, QindaTK sizes `Tk.Theme.font`
from the application font this plugin publishes and takes its families from
it, in every process that loads the toolkit
([ADR-0461](../adr/0461-qindatk-text-follows-the-platform-theme-font.md)).
The plugin's font is therefore a contract with QindaTK: it carries
`fonts.pointSize` times `accessibility.textScale`, and a font-only change
must still call `QWindowSystemInterface::handleThemeChange()`.

**Colours, radius, motion and density.** These reach a QindaTK application
only through tokens. System Monitor, QindaLink, QindaLutris, Screenshot,
Voice, Viewer and Android Applications publish the same appearance and
accessibility preferences into their own `QindaQt.Tokens` singleton through
`AppAppearance::ApplicationTokenSession`, and their root QML instantiates
`QindaQtTheme {}`. See [ADR-0460](../adr/0460-publish-qst-tokens-from-every-qindatk-first-party-app.md).
Verified by `qindaqt.app-token-session`. A token ramp already carries the
desktop text size and QindaTK does not scale it again.

The session resolves the Tokens singleton synchronously in its constructor
(`QQmlEngine::singletonInstance` by module and type name) and publishes the
fallback theme before the application loads its root QML. It must not go
through a `QQmlComponent`: as built for r56, a component left loading while
the root QML imported the same module from its dynamic plugin never
completed under Qt 6.11, so none of the installed applications published
anything and all of them kept the toolkit preset.
`publishesBeforeTheApplicationLoadsItsRootQml` pins the order.

## Verification

Run `qindaqt.qt-platform-theme`, its `-explicit-style` and `-installed` variants,
`qindaqt.qt-platform-theme-services`, `qindaqt.qt-platform-theme-menubar-private-bus`,
and `session.sessionenvironment`. The platform rows load
the built plugin into a real QApplication, constructs native Quick controls, and
uses a private D-Bus fixture with no activation directories or host settings. It
checks the shared Fusion palette, confirmed font, light/dark live transitions,
invalid-state retention, owner loss/replacement and no settings writes. The explicit-style variant retains a user-selected
Windows QStyle, and the installed variant repeats the live checks through a
relocated plugin staged without build-library lookup. Session
coverage proves defaults and explicit user override preservation. Package gates
must additionally verify installed plugin discovery with the matching Qt build.
The injected services row proves tray/menu/dialog delegation to the owned base
theme and the per-creation menubar decision from an injected host probe; the
menubar private-bus row repeats that decision against Qt's real generic theme,
starting with no registrar owner so the process-wide cache cannot pin it.
Native Wayland tray/menu interaction remains a combined session gate.

No test or package merge by itself proves that already running applications
have loaded a newly installed plugin. Session/application restart remains the
boundary for adopting new code.

The native appearance controller subscribes to `appearance.iconTheme` as well
as color preferences. A confirmed installed override replaces only the resolved
theme's icon id; empty means Follow theme and unavailable packages fall back.
QIcon and the platform `SystemIconThemeName` update from this confirmed state.
Owner loss retains the last confirmed presentation, as specified by
[ADR-0280](../adr/0280-independent-installed-icon-theme-choice.md).

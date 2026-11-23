# ADR-0466: Add the Kinetica option set, graphic-press chrome, Bauhaus stamps, and floating island panels

- **Status:** Accepted
- **Date:** 2026-11-23
- **Related:** [ADR-0455](0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md), [ADR-0459](0459-version-the-desktop-sdk-abi-with-a-portage-sub-slot.md), [ADR-0465](0465-add-the-urushi-option-set-inlay-chrome-and-multi-input-applets.md), [Kinetica guide](../shell/kinetica.md)

## Context

Every existing QindaQt dark theme uses dark charcoal, slate, or plum paired with warm gold, amber, or teal, every light theme uses cream or warm paper paired with bronze or blue, and every layout profile uses full-bleed edge-to-edge panel strips. A genuinely distinct aesthetic needs a separate color world, structural geometry, button craft, panel silhouette, desktop widget, wallpapers, and screensaver — while preserving full multi-input usability (touch, trackpad, mouse, keyboard, gamepad), upper-left Mac-style global menus, unmistakable active split-pane focus, and the frozen `SLOT="0/1"` SDK ABI.

## Decision

Add the opt-in **Kinetica** option set without altering any existing theme, decoration, or profile:

1. **Color & Typography World:** Two schema v2 themes — `qinda-kinetica-night` (*Kinetica Cobalt*, deep Klein-cobalt `#090E29` / `#101742`, electric periwinkle ink borders `#6E82FF`, Signal Coral `#FF527B`, Acid Volt `#CEFF3A`, Electric Cyan `#38F2FF`, abyssal hard shadows `#030516`) and `qinda-kinetica-press` (*Kinetica Risograph*, cool optical Bristol board `#EEF2FA` / `#FFFFFF`, vivid printing-press Cobalt ink outlines & hard shadows `#182A96`, Risograph Crimson-Coral `#C9163E`), paired with `Exo 2` and `JetBrains Mono`.
2. **Graphic-Press Chrome & 18th Button Style (`stamps`):** Extend `cornerStyle` and `titleDressing` with `"press"`, add `data/decorations/chroma-press.json`, and add the eighteenth window button style `stamps` (*Bauhaus Stamps* — tactile inked square-lozenge stamps with solid `+2px` diagonal offset shadows that physically depress on click, vivid semantic fills when active, and quiet wireframe draft outlines when inactive). Active Chroma Press titles paint a 5px tri-color printshop registration stripe, procedural Risograph halftone dot-screen wash, and bold 2px ink framing; inactive windows drop to calm flat monochrome draft outlines.
3. **Controls & Floating Dual-Island Shell (`kinetica-press`):** Add C++ `PressPlate` and `PressDivider` to `QindaQt.Controls` (solid diagonal offset shadows strictly inside Wayland item bounds, halftone corner screening, and tri-color registration strips). In `PanelPress.qml`, a full-width top bar leaves the center span transparent and floats two detached sculpted press islands around `startZone` (upper-left Mac global menu + active application) and `endZone` (system telemetry + `ClockPress` ticket-stamp clock), paired with a detached floating left-center command pod (`alignment: "center", length: 0.66`) and an intelligent-hide bottom launch pod, plus the non-interactive `kinetica-card` desktop poster widget (`KineticaCard.qml`) with a 31-dot monthly progress matrix.
4. **High-Voltage Split Focus:** `ChromeMaterial` gains `bool pressChrome = false` inside existing struct padding (preserving `sizeof(ChromeStyle) == 376` and `sizeof(ChromeRenderPlan) == 1264`). Focused split panes receive Acid Volt / Signal Coral registration caps, halftone micro-dots, and high-voltage active divider highlights while inactive siblings stay quiet monochrome drafts.
5. **Artwork & Screensaver:** Bundle five deterministic 2560×1440 graphic-art wallpapers (`tools/render-kinetica-wallpapers`, `kinetica-{bauhaus-orbit,riso-daylight,hypergrid,kinetic-waves,poster-sun}.png`) and the `kinetica-orbit` (*Kinetica Printworks*) animated screensaver.

## Consequences

- Theme catalog grows from 29 to 31 (25 schema v2); decoration documents grow from 8 to 9; button styles grow from 17 to 18; desktop applets gain `kinetica-card`; bundled wallpapers grow from 26 to 31.
- No public SDK struct layout changes; Portage `SLOT="0/1"` stays unchanged.

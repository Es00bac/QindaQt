# QindaQt visual identity

QindaQt's Pearl and Smoked Plum identity pairs warm ceramic surfaces with
rounded plum glass and restrained apricot highlights. Velvet is the dusk
variant. The character comes from shape, material and useful pictograms;
working surfaces remain calm and readable. [ADR-0109](../adr/0109-use-pearl-and-smoked-plum-app-materials.md)
supersedes the former mandatory blue/amber QindaPunk palette.

## Palette and form

| Color | Reference | Role |
| --- | --- | --- |
| Smoked Plum | `#211D27` | Dark canvas and icon outlines |
| Plum glass | `#2B2633` | Raised dark surface |
| Pearl | `#FAF5F0` | Light surfaces and icon paper |
| Apricot | `#EAB391` | Dark-theme action highlight |
| Fired clay | `#8C4D38` | Readable light-theme action color |
| Heather | `#9C86AA` | Layered application icon body |

These are authored theme and artwork values, never per-application palette
literals. Semantic foregrounds, focus, state colors and contrast belong to
[design tokens](../architecture/design-tokens.md). Application content uses
opaque backgrounds. Local translucent gradients, fine rims and rounded layers
suggest glass without sampling wallpaper. Reduced transparency and high
contrast remove these layers; text never fades with its container.

Application icons use tactile rounded silhouettes with pearl marks and a
restrained apricot detail. Navigation commands use recognizable symbolic
geometry with theme-derived tint. Color supplements shape. Places retain short
names; each special folder and file type pairs its own true color with an
emblem or content glyph, and each Qinda application has its own mark
([ADR-0283](../adr/0283-true-color-places-types-and-qinda-app-marks.md));
file grids emphasize MIME icons and image previews. Tooltips and accessible
names explain icon buttons without permanent paragraphs of instruction.

A small original glass-folder illustration adds personality to empty directories;
its generation provenance is in `data/artwork/ARTWORK.md` in the source tree.
Mascot artwork is an accent, never a substitute for actionable UI.

One document, directory or shell session occupies one ordinary app window.
QindaQt containers own task grouping, tabs and window splits; first-party apps
do not build parallel task-management systems.

## Materials and the theme catalog

Since [ADR-0206](../adr/0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)
a theme authors a material per surface (panel, popup, menu, container
chrome, window decoration, desktop icon plates): opacity, blur, an optional
vibrancy tint, border strength, an inner catch light and a shadow multiplier,
plus a radius per surface and a duration and easing per named motion. The
chrome personality (button placement and style, title material, corners,
shadow, member handle, container badge) is a separate decoration document
([ADR-0207](../adr/0207-decoration-themes-are-their-own-documents.md)) that
a color theme pairs with and the user may swap.

| Theme | Character | Decoration |
| --- | --- | --- |
| Qinda Glass light / dark | Frosted panels and title bars with a catch light, wide corners, soft deep shadow | Glass: traffic lights on the left |
| Qinda Slate | Cool graphite, faintly translucent chrome, square badges | Slate: flat symbols on the right, dotted handles |
| Qinda Paper | Warm opaque paper, small radii, light shadow | Paper: flat symbols on the right, plain handles |
| Qinda Aurora | Deep teal glass with a tinted blur and the widest corners | Aurora: traffic lights on the left |
| Qinda Studio | Opaque console dark, sharp corners, square badges | Studio: console glyphs on the right |
| Weathered Blue (document only, id `luna-classic`) | The weathered blue bar on any palette | Glyphs on the right, square badges |
| Qinda Daylight | Light, translucent panels, 8 px corners (Centered Taskbar) | Inline: wide flat cells on the right |
| Qinda Marigold | Warm greys with a yellow title tab (Corner Bar) | Inline: tab boxes on the left; double-click rolls up |
| Qinda Classic Grey | Bevelled greys, navy title bar (Program Groups) | Inline: bevel squares on the right; minimize rolls up to an icon |
| Qinda Graphite | Mid greys, black title bar (Workspace Dock) | Inline: bold grey squares on the right |
| Qind Qompany / Qind Qompany Seawall | Navy enamel plates on night, or on chalk and bone; cut corners, no blur or gloss (Ledger and Roster) | Workshop Issue: cut-corner navy title tab with a marigold livery stripe, bone keycaps on the left |
| Urushi Lacquer / Urushi Washi | Smoked obsidian lacquer with burnished gold inlay, or sunlit handmade washi with antique bronze; translucent blur and `cornerStyle: inlay` (Urushi Atelier) | Lacquer Inlay: rounded smoked-lacquer title tab with tapered gold inlay rail, recessed circular `medallions` buttons on the left |
| Kinetica Cobalt / Kinetica Risograph | Deep Klein-cobalt with Signal Coral, Acid Volt & Electric Cyan, or cool optical Bristol white with vivid printing-press Cobalt ink; opaque graphic-press plates with bold 2px ink borders, solid hard-edge diagonal offset shadows, and `cornerStyle: press` ([Kinetica](kinetica.md)) | Chroma Press: tri-color printshop registration stripe, procedural Risograph halftone active title wash, tactile Bauhaus `stamps` buttons on the left |

The shell finds themes by merging every XDG data directory, user last, so a
user directory can add or override a theme by id but can never hide the
installed set ([Layout profiles](layout-profiles.md), "Catalog directories").

The six schema v1 themes keep their authored chrome and paint every surface
opaque. Text never sits on a material the contrast gate has not checked:
QST raises a surface's opacity until both text roles pass over black and
white, and Reduce transparency turns every material solid.

## Wallpaper collection

| Wallpaper | Character |
| --- | --- |
| Jade Fold | Sea-glass folds, a warm horizon, and the former Mineral Light palette |
| Porcelain Dawn | Pale ceramic curves and diffuse apricot daylight |
| Ink Tide | Smoked glass, deep ink-blue, and restrained violet edge light |
| Qinda Punk | A chibi cyborg penguin, rooftop neon, coffee, and a rubber-duck drone |
| Compile Club | The same mascot in a warm hacker workshop; the duck cools a compiling machine |
| Qinda Bliss | Bright jade-green hills under a deep blue sky, a futuristic horizon city, and the mascot pair on a hill of reclaimed hardware |
| Horizon Arc | The mascot pair on a dark polished floor under a thin jade horizon arc |
| Light Waves | The mascot pair on a glassy platform among soft blue light waves |
| Valley Sunrise | The mascot pair on a flowering hill of retired hardware above a green valley and a sunrise city |
| Neon Harbor | The mascot pair on a rain-slick rooftop over a neon night harbor |
| Aurora Plain | The mascot pair on a glassy plain under a violet and jade aurora |
| Origin The Climb, Seawall Morning, The Lantern, The Marigold, Glassroot | Five paintings of places from *Qind Qompany: Origin of Species*, each with its subject in the right two fifths |
| Origin Stitched Ring, Origin Chalk Ring | The crew badge on a navy or a bone plate; procedural and quiet |

The last five are the owner's own AI-assisted images, credited "Jarrod C,
AI-assisted" and added beside the original six without changing them or the
default ([ADR-0286](../adr/0286-per-display-and-per-desktop-wallpapers.md));
[Wallpapers](wallpapers.md) describes how more are imported.

The seven Origin pictures belong to the [Qind Qompany](qind-qompany.md)
option set, which also brings its own shape language (cut corners, the livery
stripe, label tape, stitched seams and keycaps) without changing this default
identity.

All of them leave quiet areas for windows and icons. They share a material and
shape vocabulary rather than merely recoloring one image. The original PNGs
are 1672 × 941 pixels. Generation provenance and full prompts are preserved
with the assets in `data/wallpapers/ARTWORK.md`.

Qinda Classic Blue and the Classic Taskbar layout (ids `qinda-bliss`) are an
opt-in XP-influenced option set, not a change to the default identity: their
blue title bars, blue-tile buttons, and taskbar appear only when a user
selects that theme or layout
([ADR-0124](../adr/0124-add-qindaqt-bliss-luna-option-set.md),
[ADR-0268](../adr/0268-familiar-desktop-experiences-are-layout-and-theme-pairs.md)).
The other familiar-desktop experiences follow the same rule: original names,
colors, glyphs, and shapes, never another vendor's
([Layout profiles](layout-profiles.md#familiar-desktop-experiences)).

The packaged default theme pair uses `qinda-punk.png` as its companion
wallpaper when the default appearance has no explicit wallpaper choice. Use
[Appearance Settings](../apps/appearance-settings.md) to select artwork. The
desktop preserves an explicit user choice, including no wallpaper.
Do not make this visual identity a reason to restrict custom themes, images,
or alternative layout profiles.

The **QindaPunk** mascot adds QindaHumor: cute proportions, serious cybernetic
gear, and affectionate Linux jokes. Keep the penguin recognizable through its
jade visor, amber boots, Q patch, and determined expression. The rubber-duck
sidekick carries the visual joke. Artwork should remain readable as a desktop
background, with the characters offset from the main working area.

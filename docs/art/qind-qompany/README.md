# Qind Qompany — art direction

The option set ([ADR-0455](../../wiki/adr/0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md),
[wiki page](../../wiki/shell/qind-qompany.md)) takes its look from the owner's game *Qind Qompany:
Origin of Species*, whose own documents are the source: the story bible (the mountain, the Lantern,
the Ring, the Marigold, the crew badge), the interface design ("workshop issue": enamel plates with
cut corners, the livery stripe, label tape, stitched seams, keycaps; the night, navy, bone,
marigold, copper, teal, mint and amber tokens) and the climb.

## What was taken, and what was not

- Taken: the five interface marks, the palette and its meanings, the two typefaces (Fira Sans to
  read, Barlow for signage), the motion durations, and five places for wallpapers.
- Not taken: characters, story text, the game's HUD, its logo or its title. The desktop carries no
  lettering from the game; the crew badge appears only as the abstract stitched ring.
- Kept out on purpose: mint and cold blue-white light in pictures (the game reserves them), gloss,
  blur, glow, scanlines and holographic effects (the game's interface avoids them).

## Wallpapers

`prompts/common.md` is the brief every painting shared; each `prompts/origin-*.txt` is one
picture. `wallpapers-20261115.json` records every bundled file's hash and source. The paintings
were made one at a time with the image generation the game project uses for its look targets, and
each was inspected before it was kept: the rule for a wallpaper is that the left half and the top
band stay quiet, the subject sits in the right two fifths, and the picture still reads with its
middle covered. The two ring plates are procedural (`tools/render-stitched-ring`).

# Market and bridge drawing prompt set

Built-in still image generation/editing supplied these original raster drawing
assets. Native Qt animation supplies the exposures, posing, camera edits,
compositing and real instruments. These are production prompt specifications;
none requests a movie. Preserve transparency and inspect anatomy, registration,
cropping, style and continuity before accepting a drawing. The generator is not
trusted to verify its own result. Hashes/dimensions are in `painted-assets.json`.

## Clean bridge plate

Reference: original `assets/bridge.png`, edit target. Preserve its exact wide
composition, perspective, architecture, lighting, line work, nuanced blue night
palette, bridges/railings, holographic city advertisement, elevated roads and
1672×941 canvas. Remove all foreground/midground people, umbrellas, large man
leaning on the railing, visible vehicles, trains, drones and their specific
light trails. Reconstruct walkway, wet paving, rail lines, architecture and water
behind them. Keep a deeply detailed luminous serious anime background. No new
people, vehicles, lettering, title or border. This is a clean plate for separately
drawn actors/vehicles; do not flatten perspective or change camera.

## Ren walk drawings

References: `tools/animation-pose-guide.py`'s default eight-pose output is the
exact pose/cell layout; the first Ren drawing sheet supplies only identity,
black/orange jacket, bag, boots and rendering, never its repeated pose. Draw
eight different successive full-body walk cels in 4×2 equal cells, profile
facing right. Ren is an adult copper-brown man with short textured black hair,
silver temple implant, charcoal rain jacket with worn orange shoulders, black
trousers, practical boots and a utility bag. Follow each guide's different limb
arrangement, raised/planted foot, hip rise/fall and opposite arm swing. Poses 1/5
have opposite leading legs;3/7 are passing;2/6 lift the back foot;4/8 advance the
other knee. Keep common proportions, head scale, registration and cell floor.
Replace guide colors with proper clothing. Fine controlled anime ink, structured
cloth folds and hair, warm amber front rim and cool blue back rim. True transparent
alpha; complete head and shoes; no gradient, glow rectangle, floor, labels,
borders, guide marks or overlapping cells. Last drawing leads back into first.

The initial unguided eight-pose result repeated its leading leg and is rejected.
It is an identity reference only and is not a runtime asset.

## Steam effect drawings

Eight successive hand-painted effect cels in 4×2 equal cells on real transparent
alpha. A delicate continuous wisp of hot noodle-bowl steam has the same narrow
bottom-center emission point in every cell. Translucent vapor rises, curls
gradually sideways, separates and dissolves at the top. The curl and branches
change progressively and return to the first via continuing upward flow. Quiet
fine steam, not explosive smoke, clouds, flame or opaque cartoon swirl. Subtle
amber edge and cool blue-gray translucent body, tapered tendrils, painterly
serious-anime compositing. Let the underlying character remain visible. Equal
isolated cells, common source point/scale; no bowl, scenery, character, lettering,
border, checkerboard pixels or glow rectangle. Runtime exposes the drawings.

## Lateral bridge layout

Reference: original bridge painting for continuity and art direction. Change
camera to a side-on 35 mm view from across a pedestrian bridge in the same grand
neon city at night. A wet level walkway runs horizontally across the bottom 30 %;
far-side dark steel railing is horizontal around 67 % height. Empty foreground
walkway for later left-to-right actors with shoes near 90 % height. Beyond it:
deep layered towers, warm inhabited terraces, hanging gardens, monumental
impersonal blue AI woman's hologram, restrained magenta advertising without
readable words, lower canal and separated elevated rail/traffic routes beneath
and beyond the bridge. Warm human amber left, indigo/teal/cyan right, weathered
surfaces, credible architecture, detailed luminous painted serious anime.
Readable dark silhouette area for a commuter; nearly level camera, no fisheye.
No people, vehicles, trains, drones, baked rain-streak layer, dashboard text,
telemetry, titles or watermark. Wide 1672×941 production background.

## Traffic prop drawings

Four separate horizontal profile vehicles, one per row, on transparent alpha.
First: six-car articulated charcoal/ivory commuter maglev, amber occupied windows,
muted blue stripe, restrained red rear left and pointed cool-white nose right.
Second: weathered charcoal delivery van facing right, orange door, warm cabin,
credible dark tires. Third: small pale-gray city car facing left with muted cyan
roof accent and visible dark wheels. Fourth: worn burgundy/charcoal municipal
service car facing right, unlit amber beacon, no lettering. Parallel to the image
plane, no perspective skew; complete subjects on their horizontal baselines.
Fine painted anime ink/cel shading, cool city top reflections, warm window light,
restrained sharp details. Generous separation, no floor shadows, roads, rails,
background, glow rectangles, labels or borders. Locally animated props.

## Commuter keys

References: pose guide with phases`0,2,4,6,0,2,4,6` for exact pose/layout;
original bridge for finish/lighting. Eight full-body cels in 4×2 equal cells.
Top row is one adult woman: auburn bob, long muted teal work coat, cream scarf,
black boots, shoulder satchel, tired steady gaze. Bottom row is one adult
synthetic worker: slate-gray face/jaw seam, kind expression, ivory cropped hair,
weathered plum/charcoal clothing, narrow ocher arm band, worn boots. Both profile
right. Each row shows left contact, left support/right passing, opposite right
contact, right support/left passing. Legs exchange front/back; preserve anatomy,
hands, scale, baseline and identity. Counter arm swing, weight bob and delayed
scarf/coat folds. Serious-anime restrained ink, amber front/cool blue back light.
Complete figures, clear cell separation, actual alpha; no floor, shadow/glow
rectangle, labels, guide marks or border.

## Commuter breakdowns

References: pose guide with phases`1,3,5,7,1,3,5,7` supplies new exact poses;
commuter keys supply exact character design, finish, scale and lighting. Supply
the missing down/up drawings to interleave with the keys. Top row woman, bottom
row synthetic worker, profile right. Columns: left down/support and back foot
lifted; left up/support and other knee raised; opposite right down/support;
right up/support and other knee raised. Follow new guides, not existing key
poses. Visible support knee, lifted foot, counter arm swing, delayed cloth.
Common full-body proportions and garment detail; complete shoes, registration,
clear separation, no overlap; genuine alpha, no scenery, floor, shadows, labels,
guide circles or borders. Warm/cool lighting matches keys.

Only the woman's two rows are consumed. The worker drawings contain extra-arm
defects and remain rejected source-sheet regions. The actual breakdown row
ends near 578 px rather than half the canvas; registered crops include complete
shoes and exclude the second character. Do not assume generated cell geometry
matches the requested grid.

## Nao shoulder correction

Precise-object edit of `painted/nao-bust.png`, preserving 1086×1448 registration,
outer silhouette, face, eyes, hair, neck, hood, backpack, belts, lighting and
transparent outside alpha. Close the large empty oval sleeve opening on the
viewer's right under the hood, beside the backpack strap. Replace its hollow
and piping with continuous solid teal rain-jacket fabric and matching painted
folds/highlights. No opening, inset pocket, attached arm, sleeve tube, hand or
extra limb; a separately animated sleeve is composited in front. Keep body
contour and all unedited features aligned. Save as a new drawing rather than
overwriting the original. The tighter hand camera exposed the original hollow
shoulder seam; the corrected base is `nao-bust-closed-coat.png`.

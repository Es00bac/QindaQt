# Neon Confluence — direction and animation acceptance

The city is the subject. People carry its emotional scale. The work should feel
like a passage from an original adult anime broadcast: observed behavior,
confident cutting, expressive drawing and a city with several lives at once.
The five existing paintings are art-direction references and background keys.
The illustrated camera/rain prototype does **not** satisfy final animation acceptance.

## Visual continuity

Nao: adult, short black hair and silver forelock, weathered teal rain jacket,
silver left prosthetic forearm with restrained amber joints. Ren: adult, copper
skin, a small temple implant, charcoal outerwear with a worn orange lining.
Keep these designs and handedness across cuts. No gratuitous combat or exposition.
Faces must have intention without constant exaggerated acting. Keep incidental
people, cyborgs and synthetic people recognizably individual.

Deep blue-green architecture; warm food and human light; sparse bruised magenta
advertising; clean remote upper levels. Neon belongs to physical fixtures and
reflects in wet surfaces. Preserve readable darkness, avoid crushed blacks and
constant bloom. Distant AI imagery can be serene and impersonal rather than evil.

Composition leaves the lower-left telemetry safe area quiet. Telemetry is real,
provided by the host, and not baked into footage. No simulated instrument text.
The live monitor may be compact but never absent.

## First sequence / 118 seconds at a 24 fps master cadence

| Cut | Seconds | Lens / framing | Direction and timing | Exit / continuity |
| --- | ---: | --- | --- | --- |
| M01 | 9 | 28 mm wide, viaduct market | Locked eye-level composition. Vendor reaches for a bowl; Nao waits with shoulders heavy. Small delivery robot yields to a pedestrian. Two distant traffic streams move at different depths. Steam curls, cloth settles, rain strikes real surfaces. | Hard cut on the vendor beginning the reach. |
| M02 | 6 | 50 mm medium two-shot, same side of action | Vendor shifts weight, looks from Nao's face to the bowl. Nao lifts the prosthetic hand carefully, human hand supporting below. One natural blink, a tiny grateful smile. Fingers actually take weight. | Match action into the hands. |
| M03 | 4 | 85 mm hand insert | The warm ceramic passes from worn human fingers to metal fingertips; condensation catches amber lantern light. Vendor's hand releases only after the bowl is supported. Steam crosses depth. | Cut after transfer, before the motion stalls. |
| M04 | 6 | 35 mm rear three-quarter, lower city beyond | Nao turns toward the street, bowl held steady. A passerby temporarily occludes the lens. The giant synthetic face changes its gaze far above. Let the scale read. | Occlusion gives a clean scene cut. |
| B01 | 10 | 35 mm lateral bridge wide | Ren travels with the commuter flow; heel strike, weight transfer, jacket lag and shoulder counter-rotation. Crowd paths differ and avoid each other. Traffic moves beneath the bridge; elevated rail enters the distant layer. Slow restrained lateral tracking. | Cut while movement continues. |
| B02 | 6 | 70 mm compressed profile | Ren glances up at the remote garden terraces, returns eyes to the route, a tired neutral expression. A nearer commuter crosses at different speed. Temple light catches, never pulses like a prop toy. | Eye-line cut to the city. |
| B03 | 8 | 100 mm architecture / traffic layers | Inhabited windows, maintenance lift, maglev and service roads show different social strata. Rain drifts through actual light cones. No uniform repeating crowd. | Rail passing frame makes a directional cut. |
| R01 | 9 | 32 mm rooftop workshop wide | Nao kneels beside a drone. Ren sits with a hot can, cat chooses the warm ledge. Vent steam rises behind the garden. Upper-city windows remain remote and cold. | Cut on Nao reaching for the final connector. |
| R02 | 6 | 65 mm hands / face, three-quarter | Nao aligns and seats the connector, wrist compensates, pauses to listen; drone status changes once. Brows soften. Loose hair responds to a gust with delayed settling. | Match cut to drone waking. |
| R03 | 7 | 40 mm low, drone and skyline | Rotor turns up with convincing acceleration; drone lifts just a little, corrects attitude, Nao pulls the hand back, Ren protects the drink from the wash. Cat's ears turn before its head. | Cut on lift, not on a frozen tableau. |
| T01 | 10 | 28 mm terminal architectural wide | A nearly human synthetic traveler stands by glass while a cleaner works below. Travelers traverse several depths with coherent contact shadows. The train arrives beyond the glass. | Cut when arrival light reaches the traveler. |
| T02 | 6 | 75 mm quiet profile | Traveler blinks, gaze follows a reflection, fingertips touch a worn paper ticket. An almost-smile fails to form. Keep it subtle and specific. | Reflection match to the next setting. |
| L01 | 10 | 35 mm train interior, fixed camera | Nao sits near sleeping workers and a parent with child. Moving city light crosses faces at the train's actual cadence. Body sway and hanging straps share acceleration; individual breathing remains asynchronous. | Cut on a bright passing support column. |
| L02 | 6 | 65 mm two-shot, child and android | Child points at the harbor; android follows the gesture, shifts eyes first, then head; a small human acknowledgment. Parent's protective hand remains relaxed. | Eye-line cut outward. |
| L03 | 9 | 50 mm through-window city | Reflection of the carriage over the industrial harbor and lit homes; parallax speeds separate near supports from distant skyline. Track movement stays consistent. | Ordinary hard cut back to M01 after a dark passing column, with a seamless sound bed if enabled. |
| P01 | 6 | 35 mm market threshold | Transitional breath: ordinary pedestrians clear the frame and reveal the vendor preparing another bowl. Distinct hand action from M01, no obvious reversal. | Motion-matched loop entrance to M01. |

Durations are editorial targets, not a license to stretch short clips or hold
paintings. Adjust cuts for good acting and verified animation; do not manufacture
slow motion to meet this table. Normal playback speed is the primary review.

## Motion and editorial gates

- Character anatomy, clothing, handedness and props stay consistent. No boiling
  faces, melting hands, morphing crowds or sliding feet. Inspect frame sequences
  as well as playback. Reject an otherwise beautiful shot with broken acting.
- Physical contacts happen at the right time: fingers take weight, feet meet the
  ground, a seated body responds to train motion, cloth and hair have follow-through.
- Drawn holds are intentional, with believable breathing/blinks and secondary
  movement. Avoid unmotivated perpetual motion and uniform sine-wave acting.
- Use cuts to change attention and scale; preserve the line of action, screen
  direction and look direction. Crossfades are reserved for genuine time changes.
- Animation master cadence is 24 fps; display presentation must have measured
  stable pacing on this laptop. Do not frame-interpolate away drawn timing unless
  a shot benefits and passes normal-speed review without ghosting or rubber motion.
- No empty black flash, stale drawing, scene-allocation hitch or hard audio pop between
  shots or at the loop. Frame stalls must be measured, not hidden in average FPS.
- Review wide, medium and insert shots full-screen with the telemetry overlay.
  Typography cannot cover the action or become illegible against a bright cut.
- Audio is optional and separately controlled; no sound in the native locker.
  The final picture sequence must work silently.

## Native authoring contract

The saver is authored and rendered locally in Qt Quick. It is not a video player
and has no video-generation dependency. A reusable shot/pose document and native
workbench supply frame stepping, scrubbing, key editing and camera review.
Static painted keys establish the art direction; actual characters, props,
environment motion and cuts must be animated by the implementation. Runtime
posing consumes the shared host clock and has no independent scene timer.

Built-in image generation previously produced five 1672×941 background keys;
those are not 4K frames or animated masters. Finished native animation remains
an explicit visual and pacing gate rather than a claim established by stills.

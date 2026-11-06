# Layered animation and kitchen motion source candidate

Exact production candidate: `9ac37323b0e455e54559f4e172c2ea887791945f`.
Parent layered-study candidate: `934dd33febd249736d4f30e2aaac73a1cf5efe8a`.
Both are pushed to `fix/desktop-harmony-20261017` on qinda; its isolated feature
checkout fast-forwards cleanly. No main integration or ordinary install.

Changed paths: scene/score/catalogue and `city/CutoutFigure.qml` /
`DrawingPerformance.qml`; passive `PaintedLevel.qml`, its bounded local-joint
vertex/fragment shaders and resource declaration; generator validation; focused
animation tests; authoring/runtime wiki, ADR0414/0415, task/handoff and receipts.
No source PNGs changed. The alternate six-second acknowledgement study reuses
canonical torso/head/arm art with separate eye/mouth patches and parented wrist.
Main kitchen cameras now hold, and its cook withdrawal bends locally rather
than sliding the full arm. Canonical cuff/forearm ink survives hand replacement.

Verification at exact production source:

```sh
cmake --build build/harmony --target qindaqt-saver-studio qindaqt_animation_score_tests qindaqt_scene_residency_tests qindaqt_animation_scene_tests qindaqt_cutout_figure_tests qindaqt_studio_capture_tests qindaqt_production_document_tests qindaqt_saver_runtime_tests qindaqt_saver_presentation_tests qindaqt_saver_cadence_tests qindaqt_system_telemetry_tests -j2
ctest --test-dir build/harmony --output-on-failure -R '^qindaqt\.(system-telemetry|animation-(score|residency|cutout-figure|cutout-metadata|motion-scene|studio-failure|studio-cut-readiness|production-document)|saver-(runtime|frame-cadence|frame-presentation))$'
python3 tools/build-neon-scene-index.py --check
python3 tools/validate-docs
mkdocs build --strict
```

- Local consumer build exit0;12 focused animation/saver/Studio/telemetry CTests
  pass29.04s, including10 authoring metadata cases. Qinda consumer build exit0;
  same12 tests pass21.77s. Source trees were clean at the candidate.
- Seven final native Vulkan1920x1080 contact frames export exit0/readiness pass.
  Two unchanged sleeve regions have max1/255 channel change across release,
  while the hand moves. This is continuity evidence, not acting acceptance.
- Separate uncaptured native playback0–23.901s covers the22s kitchen and first
  part of the next location:1389 intervals,p9517.565ms,max28.796ms,0over50ms.
  It measures frameSwapped delivery, not physical scanout or the full294s edit.
- Scene index,601-document link/nav validation, strict MkDocs18.11s and diff
  whitespace checks exit0. Portable source-hashed receipts are in
  `docs/art/neon-confluence/`; native captures/logs remain ignored build output.

Limits: complex anatomy/perspective still need targeted drawings; software does
not render the local bend, reduced motion deliberately freezes acting; many
other settings/performances remain held or unfinished. Full20-scene modern
TV/film artistic quality is not achieved. Broader desktop repairs and release
qualification remain open. Process critiques are not source approvals: Astra
finished the fresh critique, Opus timed out with intermediate findings preserved.
No new critic/reviewer/model process is authorized by this handoff.

Requested next action: retain this inspectable source candidate and finish the
customer/cook acting and cut continuity before extending the method to more
settings. Independent engineering integration review requires the owner's fresh
specific request under the current quota policy; do not launch it from this file.

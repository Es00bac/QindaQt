# ADR-0406: Render the kinetic observatory with bounded 3D

- Status: Accepted
- Date: 2026-10-17

## Context and decision

The second new saver should be designed moving artwork rather than a sparse
outline placeholder. Tidal Observatory uses Qt Quick 3D's ordinary lit geometry:
a static original vector-marbling texture, a ceramic sphere, brass rings and
satellites sharing the exact ring planes. Only rigid poses and a restrained
camera move under the common capped clock. It adds the Qt6 Quick3D runtime
dependency, which packaging must declare through Portage.

The scene avoids shadow maps, screen blur, postprocessing, dynamic geometry or
texture generation and independent animation timers. Geometry has bounded ring
and segment counts. Required telemetry remains in the shared host. Reduced
motion and its own motion option stop posing; the native password UI retains
its separate compositor-protected authority. Software-only Qt Quick cannot
render Quick 3D; a missing/failed scene does not remove the common background,
telemetry or authentication.

The separate Neon Confluence painting/camera study is not the finished anime
requested by the owner. It is excluded from ordinary packages. The developer
`QINDAQT_INSTALL_NEON_STUDY` option defaults off; private fixture discovery can
still inspect source art. Wallpapers and the Neon theme can ship independently
of unfinished animated footage. Finished directed character animation remains
an explicit acceptance gate, not a claim established by the host or stills.

## Evidence and limits

The actual laptop Wayland/Vulkan window renders the Observatory and real Linux
telemetry. The private new-schema preview showed 31.8 swaps/s for the 30fps
clock plus HUD redraws. Its empty private bus deliberately has no Display1
owner, so physical mode/scale remain unknown; the real-bus preview separately
reads 1920x1080@60 and output scale1.25. This is not a physical presentation
latency measurement or an isolated GPU-cost benchmark.

Windowed QA caught the distinction between QScreen's rounded DPR2 and the
actual window's1.25 effective DPR. View-buffer readings now use actual window
size/effective DPR, covered independently from the physical Display1 join.
Dependency, package, native-greeter and presentation qualification remain
required before activation.

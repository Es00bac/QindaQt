# ADR-0402: Select decoration shape independently

Status: Accepted; candidate implementation, release gates pending.

Date: 2026-10-17

## Context and decision

A title tab was an accidental consequence of selecting the `tab` button
painter. Color themes with other button styles could not independently request
BeOS geometry, and selecting a different painter could silently remove it.

Add `appearance.windowTitleShape`: `theme`, `full-width`, or `tab`. The default
preserves existing theme/button geometry. Full width applies to every button
style; explicit tab contains the controls at the left, following BeOS. The UI
states this placement rule. A full-width bar retains the independent side choice.
Container `classic`/`split-deck` already supply independent geometry; label them
Full width and BeOS tab and deck without changing saved token compatibility.

The shared DecorationPainter resolves the shape for both live KDecoration and
Settings preview. Paint, shadow silhouette, title-bar geometry and transparent
input cutout use the same tab-width calculation. No per-theme duplicate variants
or compositor-specific drawing implementation is introduced. Contained-window
handles preserve their separate geometry. Chrome maps omit the new field at its
default and tolerate its absence, preserving old snapshots.

All authored color/light/dark themes must support both shapes. Model, map
round-trip, layout, paint/cutout and nested compositor checks are the relevant
acceptance gates. This amends ADR-0264's coupling of style and tab shape.

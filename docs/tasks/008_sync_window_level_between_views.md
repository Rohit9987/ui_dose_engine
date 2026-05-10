# Codex task: Synchronise window/level between orthogonal views

## Current status

The viewer currently supports:

- CT DICOM loading
- Axial, coronal, sagittal, and 3D views
- Mouse wheel slice scrolling
- Ctrl + mouse wheel zoom
- Middle mouse panning
- Left mouse drag window/level adjustment through VTK
- Crosshair overlay
- Crosshair realignment after resize, zoom, and pan
- HU readout tool
- Pointer tool
- Reset View button
- Status bar

Current behaviour:

- Left mouse drag changes window/level in the active 2D view.
- However, axial, coronal, and sagittal views each keep independent window/level values.

This should be changed so all three orthogonal CT views share the same window/level.

---

## Goal

Synchronise CT window/level across the three 2D views.

When the user adjusts window/level in any one view:

- axial
- coronal
- sagittal

the updated window/level values should be applied to all three views.

Also display the current window/level values in the status bar while the user is adjusting them.

Do not implement sliders or a side panel in this task.

---

## Required behaviour

After implementation:

- Left mouse drag in axial view adjusts window/level.
- The same window/level is immediately applied to coronal and sagittal views.
- Left mouse drag in coronal view adjusts window/level.
- The same window/level is immediately applied to axial and sagittal views.
- Left mouse drag in sagittal view adjusts window/level.
- The same window/level is immediately applied to axial and coronal views.
- The status bar displays the current window/level while dragging.
- Existing features remain unchanged:
  - slice scrolling
  - Ctrl + mouse wheel zoom
  - middle mouse pan
  - crosshair
  - HU readout
  - Reset View
  - Pointer tool

---

## Do not implement yet

Do not implement:

- Window/level sliders
- Side panel
- Preset buttons
- Floating overlay controls
- Right-click window/level
- New toolbar `W/L` button

These can be added later after the sidebar is planned properly.

---

## Shared window/level state

The three slice views should share one global CT display setting.

Suggested members in `MainWindow`:

```cpp
double currentWindow_ = 400.0;
double currentLevel_ = 40.0;
bool applyingWindowLevel_ = false;

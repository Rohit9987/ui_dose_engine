# Codex task: Add status bar, HU readout tool, and pointer tool

## Current status

The viewer already supports:

- CT DICOM loading
- Axial, coronal, sagittal, and 3D views
- Mouse wheel slice scrolling
- Ctrl + mouse wheel zoom
- Crosshair overlay
- Crosshair resize realignment

Now add a bottom status bar and a simple tool-mode system with two top-bar buttons:

1. Pointer tool
2. HU readout tool

---

## Goal

Add:

1. A `QStatusBar` at the bottom of the main window.
2. A top toolbar button labelled `Pointer`.
3. A top toolbar button labelled `HU`.
4. HU readout functionality when the HU tool is active.

When the HU tool is active, moving the mouse over any 2D CT view should display the HU value at the current mouse position in the status bar.

When the Pointer tool is active, the viewer should return to normal interaction mode.

Existing mouse interactions should continue to work:

- Mouse wheel slice scrolling
- Ctrl + mouse wheel zoom
- Existing crosshair behaviour

---

## Required behaviour

### Main window

Add a status bar at the bottom of the application.

Initial status message:

```text
Ready

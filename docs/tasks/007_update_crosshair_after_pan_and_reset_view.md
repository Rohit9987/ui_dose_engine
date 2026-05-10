# Codex task: Update crosshair after pan and add reset-view button

## Current status

The viewer currently supports:

- CT DICOM loading
- Axial, coronal, sagittal, and 3D views
- Mouse wheel slice scrolling
- Ctrl + mouse wheel zoom
- Middle mouse drag panning
- Crosshair overlay
- Crosshair resize realignment
- HU readout tool
- Pointer tool
- Status bar

Current issue:

- When the user pans the CT image using the middle mouse button, the CT image moves, but the crosshair overlay does not automatically update to the new screen position.
- The crosshair remains visually stuck in the old widget/display position until another event causes it to update.

Also add a new toolbar button to reset the display back to the default initial view.

---

## Goal

Implement two improvements:

1. Update the crosshair overlay automatically after VTK camera interaction, especially middle-mouse panning.
2. Add a new toolbar button called `Reset View` that restores the axial, coronal, and sagittal views to the default fitted display.

---

## Required behaviour

After this change:

- Middle mouse drag pan should still work.
- After panning, the crosshair should remain aligned with the correct CT voxel position.
- Ctrl + mouse wheel zoom should still work.
- After zooming, the crosshair should remain aligned.
- Slice scrolling should still work.
- HU readout should still work.
- The new `Reset View` button should restore all 2D views to the default fitted image view.
- The reset button should not reload the DICOM files from disk.
- The reset button should only reset the camera/display view.

---

## Toolbar change

Add a new toolbar action:

```text
Reset View

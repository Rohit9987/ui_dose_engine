# Codex task: Add default crosshair and fit-to-window zoom

## Goal

Implement two viewer improvements:

1. Add a default crosshair to the three orthogonal 2D views:
   - axial
   - coronal
   - sagittal

2. Set the initial camera zoom so that the CT image fits nicely inside each 2D viewer window, with a small amount of extra zoom.

The 3D view should not show a crosshair.

---

## Required behaviour

After loading a CT DICOM series:

- The axial, coronal, and sagittal views should each show a crosshair.
- The crosshair should initially pass through the centre of the volume.
- The crosshair should be visible over the CT image.
- The crosshair should not modify the CT image data.
- The three 2D views should share one crosshair position representing the intersection of the axial, coronal, and sagittal slice planes.
- When the user scrolls in the axial view, update the shared Z position and update the crosshair in all three views.
- When the user scrolls in the coronal view, update the shared Y position and update the crosshair in all three views.
- When the user scrolls in the sagittal view, update the shared X position and update the crosshair in all three views.
- The crosshair should show the current intersection of the three displayed orthogonal planes.
- Each 2D view should automatically fit the displayed CT slice to the available window size.
- The image should fill the viewer nicely, with slight extra zoom.
- The user should still be able to use existing interactions:
  - mouse wheel slice scrolling
  - Ctrl + mouse wheel zoom
- Existing DICOM loading should remain unchanged.
- Existing 3D view should remain unchanged except for any necessary refactoring.

---

## Files likely to modify

```text
src/viewer/SliceView.h
src/viewer/SliceView.cpp

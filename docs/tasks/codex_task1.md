# Codex task: Add slice scrolling

## Goal

Add mouse wheel slice scrolling to the axial, coronal, and sagittal viewers.

## Requirements

- Modify `SliceView`.
- Each `SliceView` should track:
  - current slice index
  - minimum slice index
  - maximum slice index
- Mouse wheel should move forward/backward through slices.
- Clamp slice index to valid range.
- Update the VTK viewer after scrolling.
- Do not affect the 3D view.
- Keep the existing DICOM loading workflow unchanged.

## Files likely to modify

- `src/viewer/SliceView.h`
- `src/viewer/SliceView.cpp`

## Acceptance test

After loading a CT DICOM folder:

- Mouse wheel over axial view scrolls through axial slices.
- Mouse wheel over coronal view scrolls through coronal slices.
- Mouse wheel over sagittal view scrolls through sagittal slices.
- Program should not crash when scrolling beyond the first or last slice.

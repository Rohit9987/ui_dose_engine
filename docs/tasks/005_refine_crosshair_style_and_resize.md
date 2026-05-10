# Codex task: Refine crosshair style and update on resize

## Current status

The Qt overlay crosshair now works and is correctly aligned with the CT image.

However, two refinements are needed:

1. The crosshair is bright red and visually distracting.
2. When the application window is resized, maximised, or restored, the crosshair does not automatically move to the correct new overlay position.

---

## Goal

Improve the crosshair appearance and make the crosshair automatically realign after window resize events.

---

## Required behaviour

After this change:

- The crosshair should be less visually distracting than bright red.
- The crosshair should remain clearly visible on CT images.
- The crosshair should automatically update when:
  - the main window is resized
  - the window is maximised
  - the window is restored from maximised state
  - the individual viewer widget changes size
- The crosshair should remain aligned after:
  - slice scrolling
  - Ctrl + mouse wheel zoom
  - window resizing
- Existing DICOM loading, scrolling, and zoom behaviour should remain unchanged.

---

## Files likely to modify

```text
src/viewer/SliceView.h
src/viewer/SliceView.cpp

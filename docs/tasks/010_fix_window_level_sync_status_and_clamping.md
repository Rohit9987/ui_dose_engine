# Codex task: Fix window/level synchronisation, status bar display, and brightness clamping

## Current problem

The previous window/level synchronisation implementation did not work correctly.

Observed problems:

1. The CT display is too grey/bright after loading.
2. The axial, coronal, and sagittal views are not synchronising their window/level values.
3. The status bar does not show the current window/level values during left-mouse window/level interaction.
4. When dragging left/right aggressively, the image can still become too bright, inverted, washed out, or unusable.
5. The previous clamp task did not fully prevent unstable display values.

This task should repair the existing implementation.

Do not add sliders or a side panel yet.

---

## Goal

Fix the existing VTK left-mouse window/level behaviour so that:

- All three orthogonal CT views share the same window/level.
- Window/level changes in one view update the other two views.
- The status bar displays the current window/level while the user drags.
- The CT display does not become all grey, all white, inverted, or unstable.
- The default display after loading is appropriate for CT.

---

## Required behaviour

After loading a CT DICOM series:

- All three 2D views should start with:

```text
Window = 200
Level  = 40

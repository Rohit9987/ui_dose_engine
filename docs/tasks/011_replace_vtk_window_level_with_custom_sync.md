# Codex task: Replace VTK default window/level with custom synchronised window/level

## Current problem

The current window/level implementation is not working.

Observed behaviour:

1. Axial, coronal, and sagittal views do not synchronise window/level.
2. The CT contrast becomes worse when trying to drag left/right.
3. The display becomes washed out/grey/too bright.
4. Changing the default window from 400 to 200 only slightly improves the display.
5. The status bar does not reliably show the current window/level during interaction.

The likely root cause is that VTK's built-in left-mouse window/level interaction is changing each `vtkImageViewer2` independently, and the application is trying to synchronise after the fact.

This task should replace that behaviour with a custom application-controlled window/level interaction.

---

## Goal

Implement custom synchronised CT window/level interaction.

The application should own one global CT display setting:

```cpp
Window
Level

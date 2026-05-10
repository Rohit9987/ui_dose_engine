# Codex task: Add Ctrl + mouse wheel zoom to all VTK views

## Goal

Add zoom interaction using `Ctrl + mouse wheel` in all four viewer panels:

1. Axial view
2. Coronal view
3. Sagittal view
4. 3D view

The existing normal mouse wheel behaviour for slice scrolling should remain unchanged in the 2D slice views.

---

## Required behaviour

### In 2D slice views

For `SliceView`:

- Mouse wheel alone should continue to scroll through slices.
- `Ctrl + mouse wheel up` should zoom in.
- `Ctrl + mouse wheel down` should zoom out.
- Zoom should be centred on the current view.
- Zoom should not change the current slice index.
- Zoom should work independently in axial, coronal, and sagittal views.

### In 3D view

For `View3D`:

- `Ctrl + mouse wheel up` should zoom in.
- `Ctrl + mouse wheel down` should zoom out.
- Zoom should use the active camera.
- The 3D view does not need slice scrolling.

---

## Files likely to modify

```text
src/viewer/SliceView.h
src/viewer/SliceView.cpp
src/viewer/View3D.h
src/viewer/View3D.cpp

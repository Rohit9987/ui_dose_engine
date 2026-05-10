# Codex task: Fix crosshair overlay and initial fit zoom

## Current problem

The previous crosshair implementation is not working correctly.

Observed behaviour:

- The crosshair does not appear as two clean lines overlaid on the CT image.
- Small points or line fragments appear beside the CT image instead.
- The crosshair does not update correctly when scrolling through slices.
- The crosshair does not update correctly after zooming.
- The initial image zoom does not fit the image nicely inside each 2D view.

The current implementation should be replaced if needed.

---

## Goal

Implement a robust crosshair overlay for the three 2D views:

1. Axial
2. Coronal
3. Sagittal

The crosshair should be drawn as a 2D overlay on top of the rendered image, not as incorrectly positioned 3D world-line actors.

Also improve the initial fit-to-window zoom so that each CT view fills its panel better.

---

## Required behaviour

After loading a CT DICOM series:

- Axial view shows a clean crosshair over the CT.
- Coronal view shows a clean crosshair over the CT.
- Sagittal view shows a clean crosshair over the CT.
- The crosshair lines should be thin and visible.
- The crosshair should appear on top of the image.
- The crosshair should not appear beside the CT image.
- Mouse wheel slice scrolling should continue to work.
- Ctrl + mouse wheel zoom should continue to work.
- The crosshair should update after slice scrolling.
- The crosshair should update after zooming.
- The image should initially fit the panel better than it currently does.

---

## Important design correction

Do not draw the crosshair using ordinary `vtkActor` line actors in 3D world coordinates unless the coordinate transform is handled correctly.

For this implementation, prefer a **2D overlay crosshair**.

Use one of the following approaches:

### Preferred approach: Qt overlay painting

Draw the crosshair using Qt painting on top of the `QVTKOpenGLNativeWidget`.

This can be done by creating an overlay widget or by subclassing/using an event filter.

The crosshair should be drawn in widget pixel coordinates.

Advantages:

- Always appears above the CT image.
- Not affected by VTK camera clipping.
- Easier to keep visible.
- Easier to control line style.

### Alternative acceptable approach: VTK 2D actors

Use `vtkActor2D`, `vtkPolyDataMapper2D`, and display coordinates.

Do not use normal `vtkActor` unless the crosshair is correctly transformed into the same slice plane and camera space.

---

## Preferred implementation: Qt overlay widget

Implement a small transparent overlay widget inside `SliceView`.

Suggested class:

```cpp
class CrosshairOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit CrosshairOverlay(QWidget* parent = nullptr);

    void setCrosshairPosition(const QPointF& pos);
    void setCrosshairVisible(bool visible);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPointF crosshairPosition_;
    bool crosshairVisible_ = false;
};

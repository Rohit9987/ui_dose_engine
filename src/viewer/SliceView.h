#pragma once

#include <functional>

#include <QPoint>
#include <QWidget>

#include <vtkSmartPointer.h>

#include "model/ImageVolume.h"

class CrosshairOverlay;
class QLabel;
class QVTKOpenGLNativeWidget;
class vtkCallbackCommand;
class vtkGenericOpenGLRenderWindow;
class vtkImageViewer2;

class SliceView : public QWidget
{
public:
  enum class Orientation
  {
    Axial,
    Coronal,
    Sagittal
  };

  enum class ToolMode
  {
    Pointer,
    HuReadout
  };

  enum class WindowLevelDragPhase
  {
    Begin,
    Update,
    End
  };

  SliceView(const QString& title, Orientation orientation, QWidget* parent = nullptr);
  ~SliceView() override;

  void setVolume(const ImageVolume& volume);
  void setToolMode(ToolMode toolMode);
  void setStatusMessageCallback(std::function<void(const QString&)> callback);
  void setWindowLevelDragCallback(
    std::function<void(SliceView*, WindowLevelDragPhase, int, int)> callback);
  void setWindowLevel(double window, double level);
  void resetView();

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  void configureViewer();
  int defaultSliceForCurrentOrientation() const;
  void updateSliceRange();
  void applyCurrentSlice();
  void applyZoom(double factor);
  void updateCrosshairOverlay();
  void fitImageToWindow();
  int sliceForOrientation(Orientation orientation) const;
  void syncOverlayGeometry();
  void requestCrosshairRefresh();
  void beginWindowLevelDrag(const QPoint& position);
  void updateWindowLevelDrag(const QPoint& position);
  void endWindowLevelDrag(const QPoint& position);
  void updateHuReadout(const QPoint& position);
  QString formatHuReadout(int i, int j, int k, double worldX, double worldY, double worldZ, double value) const;

  Orientation orientation_;
  QLabel* titleLabel_;
  QVTKOpenGLNativeWidget* vtkWidget_;
  CrosshairOverlay* crosshairOverlay_;
  vtkSmartPointer<vtkCallbackCommand> interactionCallback_;
  vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow_;
  vtkSmartPointer<vtkImageViewer2> viewer_;
  int currentSlice_;
  int minSlice_;
  int maxSlice_;
  bool crosshairRefreshPending_;
  bool windowLevelDragging_;
  QPoint windowLevelDragStart_;
  ToolMode toolMode_;
  std::function<void(const QString&)> statusMessageCallback_;
  std::function<void(SliceView*, WindowLevelDragPhase, int, int)> windowLevelDragCallback_;
};

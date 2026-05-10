#pragma once

#include <QWidget>

#include <vtkSmartPointer.h>

#include "model/ImageVolume.h"

class QLabel;
class QVTKOpenGLNativeWidget;
class vtkActor;
class vtkCubeSource;
class vtkGenericOpenGLRenderWindow;
class vtkPolyDataMapper;
class vtkRenderer;

class View3D : public QWidget
{
public:
  explicit View3D(const QString& title, QWidget* parent = nullptr);

  void setVolume(const ImageVolume& volume);
  void showPlaceholder();

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  void updateCubeBounds(const double bounds[6]);
  void applyZoom(double factor);

  QLabel* titleLabel_;
  QVTKOpenGLNativeWidget* vtkWidget_;
  vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow_;
  vtkSmartPointer<vtkRenderer> renderer_;
  vtkSmartPointer<vtkCubeSource> cubeSource_;
  vtkSmartPointer<vtkPolyDataMapper> cubeMapper_;
  vtkSmartPointer<vtkActor> cubeActor_;
};

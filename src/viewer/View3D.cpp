#include "View3D.h"

#include <QEvent>
#include <QLabel>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <QVTKOpenGLNativeWidget.h>

#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkCubeSource.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>

View3D::View3D(const QString& title, QWidget* parent)
  : QWidget(parent)
  , titleLabel_(new QLabel(title, this))
  , vtkWidget_(new QVTKOpenGLNativeWidget(this))
  , renderWindow_(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New())
  , renderer_(vtkSmartPointer<vtkRenderer>::New())
  , cubeSource_(vtkSmartPointer<vtkCubeSource>::New())
  , cubeMapper_(vtkSmartPointer<vtkPolyDataMapper>::New())
  , cubeActor_(vtkSmartPointer<vtkActor>::New())
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(4);
  layout->addWidget(titleLabel_);
  layout->addWidget(vtkWidget_, 1);

  titleLabel_->setAlignment(Qt::AlignCenter);

  vtkWidget_->setRenderWindow(renderWindow_);
  vtkWidget_->installEventFilter(this);
  renderWindow_->AddRenderer(renderer_);

  cubeMapper_->SetInputConnection(cubeSource_->GetOutputPort());
  cubeActor_->SetMapper(cubeMapper_);
  cubeActor_->GetProperty()->SetRepresentationToWireframe();
  cubeActor_->GetProperty()->SetColor(0.90, 0.90, 0.95);
  cubeActor_->GetProperty()->SetLineWidth(1.5F);

  renderer_->AddActor(cubeActor_);
  renderer_->SetBackground(0.10, 0.12, 0.18);
  renderer_->SetBackground2(0.20, 0.24, 0.32);
  renderer_->GradientBackgroundOn();

  showPlaceholder();
}

void View3D::setVolume(const ImageVolume& volume)
{
  if (!volume.isValid()) {
    showPlaceholder();
    return;
  }

  double bounds[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
  volume.imageData()->GetBounds(bounds);
  updateCubeBounds(bounds);
}

void View3D::showPlaceholder()
{
  const double bounds[6] = { -100.0, 100.0, -100.0, 100.0, -100.0, 100.0 };
  updateCubeBounds(bounds);
}

bool View3D::eventFilter(QObject* watched, QEvent* event)
{
  if (watched == vtkWidget_ && event->type() == QEvent::Wheel) {
    auto* wheelEvent = static_cast<QWheelEvent*>(event);
    const int delta = wheelEvent->angleDelta().y();
    if (delta != 0 && wheelEvent->modifiers().testFlag(Qt::ControlModifier)) {
      applyZoom((delta > 0) ? 1.2 : (1.0 / 1.2));
      wheelEvent->accept();
      return true;
    }
  }

  return QWidget::eventFilter(watched, event);
}

void View3D::updateCubeBounds(const double bounds[6])
{
  cubeSource_->SetBounds(bounds);
  cubeSource_->Update();

  renderer_->ResetCamera();
  renderWindow_->Render();
}

void View3D::applyZoom(double factor)
{
  renderer_->GetActiveCamera()->Zoom(factor);
  renderWindow_->Render();
}

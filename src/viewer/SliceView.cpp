#include "SliceView.h"

#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPointF>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <vector>

#include <QVTKOpenGLNativeWidget.h>

#include <vtkCallbackCommand.h>
#include <vtkCamera.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageActor.h>
#include <vtkImageData.h>
#include <vtkImageProperty.h>
#include <vtkImageViewer2.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>

class CrosshairOverlay : public QWidget
{
public:
  explicit CrosshairOverlay(QWidget* parent = nullptr)
    : QWidget(parent)
  {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_AlwaysStackOnTop);
    hide();
  }

  void setCrosshairPosition(const QPointF& position)
  {
    crosshairPosition_ = position;
    update();
  }

  void setCrosshairVisible(bool visible)
  {
    setVisible(visible);
    update();
  }

protected:
  void paintEvent(QPaintEvent* event) override
  {
    QWidget::paintEvent(event);
    if (!isVisible()) {
      return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(QPen(QColor(200, 215, 220, 160), 1));

    constexpr double gapRadius = 8.0;
    const double x = crosshairPosition_.x();
    const double y = crosshairPosition_.y();
    painter.drawLine(QPointF(x, 0.0), QPointF(x, std::max(0.0, y - gapRadius)));
    painter.drawLine(QPointF(x, std::min(static_cast<double>(height()), y + gapRadius)),
      QPointF(x, height()));
    painter.drawLine(QPointF(0.0, y), QPointF(std::max(0.0, x - gapRadius), y));
    painter.drawLine(QPointF(std::min(static_cast<double>(width()), x + gapRadius), y),
      QPointF(width(), y));
  }

private:
  QPointF crosshairPosition_;
};

namespace
{
struct SharedCrosshairState
{
  bool initialized = false;
  int x = 0;
  int y = 0;
  int z = 0;
  std::vector<SliceView*> views;
};

SharedCrosshairState& sharedCrosshairState()
{
  static SharedCrosshairState state;
  return state;
}
} // namespace

SliceView::SliceView(const QString& title, Orientation orientation, QWidget* parent)
  : QWidget(parent)
  , orientation_(orientation)
  , titleLabel_(new QLabel(title, this))
  , vtkWidget_(new QVTKOpenGLNativeWidget(this))
  , crosshairOverlay_(new CrosshairOverlay(vtkWidget_))
  , interactionCallback_(vtkSmartPointer<vtkCallbackCommand>::New())
  , renderWindow_(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New())
  , viewer_(vtkSmartPointer<vtkImageViewer2>::New())
  , currentSlice_(0)
  , minSlice_(0)
  , maxSlice_(0)
  , crosshairRefreshPending_(false)
  , windowLevelDragging_(false)
  , toolMode_(ToolMode::Pointer)
{
  sharedCrosshairState().views.push_back(this);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(4);
  layout->addWidget(titleLabel_);
  layout->addWidget(vtkWidget_, 1);

  titleLabel_->setAlignment(Qt::AlignCenter);

  vtkWidget_->setRenderWindow(renderWindow_);
  vtkWidget_->installEventFilter(this);
  vtkWidget_->setMouseTracking(true);
  installEventFilter(this);
  viewer_->SetRenderWindow(renderWindow_);
  viewer_->SetupInteractor(vtkWidget_->interactor());

  interactionCallback_->SetClientData(this);
  interactionCallback_->SetCallback([](vtkObject*, unsigned long, void* clientData, void*) {
    auto* self = static_cast<SliceView*>(clientData);
    self->requestCrosshairRefresh();
  });
  vtkWidget_->interactor()->AddObserver(vtkCommand::InteractionEvent, interactionCallback_);
  vtkWidget_->interactor()->AddObserver(vtkCommand::EndInteractionEvent, interactionCallback_);

  configureViewer();
  syncOverlayGeometry();
}

SliceView::~SliceView()
{
  auto& views = sharedCrosshairState().views;
  views.erase(std::remove(views.begin(), views.end(), this), views.end());
}

void SliceView::setVolume(const ImageVolume& volume)
{
  if (!volume.isValid()) {
    return;
  }

  viewer_->SetInputData(volume.imageData());
  updateSliceRange();
  auto& sharedState = sharedCrosshairState();
  if (!sharedState.initialized) {
    int extent[6] = { 0, 0, 0, 0, 0, 0 };
    volume.imageData()->GetExtent(extent);
    sharedState.x = (extent[0] + extent[1]) / 2;
    sharedState.y = (extent[2] + extent[3]) / 2;
    sharedState.z = (extent[4] + extent[5]) / 2;
    sharedState.initialized = true;
  }

  currentSlice_ = sliceForOrientation(orientation_);
  applyCurrentSlice();
  fitImageToWindow();
}

void SliceView::setToolMode(ToolMode toolMode)
{
  toolMode_ = toolMode;
  if (toolMode_ != ToolMode::HuReadout && statusMessageCallback_) {
    statusMessageCallback_({});
  }
}

void SliceView::setStatusMessageCallback(std::function<void(const QString&)> callback)
{
  statusMessageCallback_ = std::move(callback);
}

void SliceView::setWindowLevelDragCallback(
  std::function<void(SliceView*, WindowLevelDragPhase, int, int)> callback)
{
  windowLevelDragCallback_ = std::move(callback);
}

void SliceView::setWindowLevel(double window, double level)
{
  viewer_->SetColorWindow(window);
  viewer_->SetColorLevel(level);

  vtkImageActor* imageActor = viewer_->GetImageActor();
  if (imageActor != nullptr && imageActor->GetProperty() != nullptr) {
    imageActor->GetProperty()->SetColorWindow(window);
    imageActor->GetProperty()->SetColorLevel(level);
  }

  if (viewer_->GetInput() != nullptr) {
    renderWindow_->Render();
  }
}

void SliceView::resetView()
{
  if (viewer_->GetInput() == nullptr) {
    return;
  }

  fitImageToWindow();
  if (toolMode_ != ToolMode::HuReadout && statusMessageCallback_) {
    statusMessageCallback_({});
  }
}

void SliceView::configureViewer()
{
  switch (orientation_) {
    case Orientation::Axial:
      viewer_->SetSliceOrientationToXY();
      break;
    case Orientation::Coronal:
      viewer_->SetSliceOrientationToXZ();
      break;
    case Orientation::Sagittal:
      viewer_->SetSliceOrientationToYZ();
      break;
  }

  viewer_->GetRenderer()->SetBackground(0.08, 0.08, 0.10);
}

bool SliceView::eventFilter(QObject* watched, QEvent* event)
{
  if (watched == vtkWidget_ || watched == this) {
    if (event->type() == QEvent::Resize || event->type() == QEvent::Show ||
      event->type() == QEvent::LayoutRequest || event->type() == QEvent::WindowStateChange) {
      requestCrosshairRefresh();
    }
  }

  if (watched == vtkWidget_) {
    if (viewer_->GetInput() != nullptr) {
      if (event->type() == QEvent::MouseButtonPress) {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
          beginWindowLevelDrag(mouseEvent->pos());
          mouseEvent->accept();
          return true;
        }
      }

      if (event->type() == QEvent::MouseMove && windowLevelDragging_) {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        updateWindowLevelDrag(mouseEvent->pos());
        mouseEvent->accept();
        return true;
      }

      if (event->type() == QEvent::MouseButtonRelease && windowLevelDragging_) {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
          endWindowLevelDrag(mouseEvent->pos());
          mouseEvent->accept();
          return true;
        }
      }
    }

    if (event->type() == QEvent::MouseMove && toolMode_ == ToolMode::HuReadout &&
      viewer_->GetInput() != nullptr) {
      auto* mouseEvent = static_cast<QMouseEvent*>(event);
      updateHuReadout(mouseEvent->pos());
    }

    if (event->type() == QEvent::Leave && statusMessageCallback_) {
      statusMessageCallback_({});
    }

    if ((event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::MouseMove) &&
      viewer_->GetInput() != nullptr) {
      requestCrosshairRefresh();
    }

    if (event->type() == QEvent::Wheel && viewer_->GetInput() != nullptr) {
      auto* wheelEvent = static_cast<QWheelEvent*>(event);
      const int delta = wheelEvent->angleDelta().y();
      if (delta != 0) {
        if (wheelEvent->modifiers().testFlag(Qt::ControlModifier)) {
          applyZoom((delta > 0) ? 1.2 : (1.0 / 1.2));
          wheelEvent->accept();
          return true;
        }

        currentSlice_ += (delta > 0) ? 1 : -1;
        applyCurrentSlice();
        wheelEvent->accept();
        return true;
      }
    }
  }

  return QWidget::eventFilter(watched, event);
}

int SliceView::defaultSliceForCurrentOrientation() const
{
  int extent[6] = { 0, 0, 0, 0, 0, 0 };
  viewer_->GetInput()->GetExtent(extent);

  switch (orientation_) {
    case Orientation::Axial:
      return (extent[4] + extent[5]) / 2;
    case Orientation::Coronal:
      return (extent[2] + extent[3]) / 2;
    case Orientation::Sagittal:
      return (extent[0] + extent[1]) / 2;
  }

  return 0;
}

void SliceView::updateSliceRange()
{
  int extent[6] = { 0, 0, 0, 0, 0, 0 };
  viewer_->GetInput()->GetExtent(extent);

  switch (orientation_) {
    case Orientation::Axial:
      minSlice_ = extent[4];
      maxSlice_ = extent[5];
      break;
    case Orientation::Coronal:
      minSlice_ = extent[2];
      maxSlice_ = extent[3];
      break;
    case Orientation::Sagittal:
      minSlice_ = extent[0];
      maxSlice_ = extent[1];
      break;
  }
}

void SliceView::applyCurrentSlice()
{
  currentSlice_ = std::clamp(currentSlice_, minSlice_, maxSlice_);
  viewer_->SetSlice(currentSlice_);

  auto& sharedState = sharedCrosshairState();
  switch (orientation_) {
    case Orientation::Axial:
      sharedState.z = currentSlice_;
      break;
    case Orientation::Coronal:
      sharedState.y = currentSlice_;
      break;
    case Orientation::Sagittal:
      sharedState.x = currentSlice_;
      break;
  }

  for (SliceView* view : sharedState.views) {
    if (view != nullptr && view->viewer_->GetInput() != nullptr) {
      if (view == this) {
        view->renderWindow_->Render();
      }
      view->updateCrosshairOverlay();
    }
  }
}

void SliceView::applyZoom(double factor)
{
  viewer_->GetRenderer()->GetActiveCamera()->Zoom(factor);
  renderWindow_->Render();
  updateCrosshairOverlay();
}

void SliceView::updateCrosshairOverlay()
{
  vtkImageData* image = viewer_->GetInput();
  if (image == nullptr) {
    crosshairOverlay_->setCrosshairVisible(false);
    return;
  }

  double origin[3] = { 0.0, 0.0, 0.0 };
  double spacing[3] = { 1.0, 1.0, 1.0 };
  image->GetOrigin(origin);
  image->GetSpacing(spacing);

  const auto world = [&](int axis, int index) {
    return origin[axis] + spacing[axis] * static_cast<double>(index);
  };

  const auto& sharedState = sharedCrosshairState();
  double worldPoint[3] = { 0.0, 0.0, 0.0 };

  switch (orientation_) {
    case Orientation::Axial:
      worldPoint[0] = world(0, sharedState.x);
      worldPoint[1] = world(1, sharedState.y);
      worldPoint[2] = world(2, currentSlice_);
      break;
    case Orientation::Coronal:
      worldPoint[0] = world(0, sharedState.x);
      worldPoint[1] = world(1, currentSlice_);
      worldPoint[2] = world(2, sharedState.z);
      break;
    case Orientation::Sagittal:
      worldPoint[0] = world(0, currentSlice_);
      worldPoint[1] = world(1, sharedState.y);
      worldPoint[2] = world(2, sharedState.z);
      break;
  }

  double displayPoint[3] = { 0.0, 0.0, 0.0 };
  viewer_->GetRenderer()->SetWorldPoint(worldPoint[0], worldPoint[1], worldPoint[2], 1.0);
  viewer_->GetRenderer()->WorldToDisplay();
  viewer_->GetRenderer()->GetDisplayPoint(displayPoint);

  if (!std::isfinite(displayPoint[0]) || !std::isfinite(displayPoint[1])) {
    crosshairOverlay_->setCrosshairVisible(false);
    return;
  }

  const QPointF overlayPoint(displayPoint[0], vtkWidget_->height() - displayPoint[1]);
  crosshairOverlay_->setCrosshairPosition(overlayPoint);
  crosshairOverlay_->setCrosshairVisible(true);
  crosshairOverlay_->raise();
}

void SliceView::fitImageToWindow()
{
  viewer_->GetRenderer()->ResetCamera();
  vtkImageData* image = viewer_->GetInput();
  vtkCamera* camera = viewer_->GetRenderer()->GetActiveCamera();
  if (image != nullptr && camera != nullptr) {
    int extent[6] = { 0, 0, 0, 0, 0, 0 };
    double spacing[3] = { 1.0, 1.0, 1.0 };
    image->GetExtent(extent);
    image->GetSpacing(spacing);

    double imageWidth = 1.0;
    double imageHeight = 1.0;
    switch (orientation_) {
      case Orientation::Axial:
        imageWidth = std::abs(spacing[0]) * static_cast<double>(extent[1] - extent[0] + 1);
        imageHeight = std::abs(spacing[1]) * static_cast<double>(extent[3] - extent[2] + 1);
        break;
      case Orientation::Coronal:
        imageWidth = std::abs(spacing[0]) * static_cast<double>(extent[1] - extent[0] + 1);
        imageHeight = std::abs(spacing[2]) * static_cast<double>(extent[5] - extent[4] + 1);
        break;
      case Orientation::Sagittal:
        imageWidth = std::abs(spacing[1]) * static_cast<double>(extent[3] - extent[2] + 1);
        imageHeight = std::abs(spacing[2]) * static_cast<double>(extent[5] - extent[4] + 1);
        break;
    }

    const double widgetWidth = std::max(1, vtkWidget_->width());
    const double widgetHeight = std::max(1, vtkWidget_->height());
    const double aspect = widgetWidth / widgetHeight;
    const double fitScale = std::max(imageHeight * 0.5, imageWidth / (2.0 * aspect));

    camera->ParallelProjectionOn();
    camera->SetParallelScale(fitScale / 1.08);
  }

  renderWindow_->Render();
  updateCrosshairOverlay();
}

int SliceView::sliceForOrientation(Orientation orientation) const
{
  const auto& sharedState = sharedCrosshairState();

  switch (orientation) {
    case Orientation::Axial:
      return sharedState.initialized ? sharedState.z : defaultSliceForCurrentOrientation();
    case Orientation::Coronal:
      return sharedState.initialized ? sharedState.y : defaultSliceForCurrentOrientation();
    case Orientation::Sagittal:
      return sharedState.initialized ? sharedState.x : defaultSliceForCurrentOrientation();
  }

  return 0;
}

void SliceView::syncOverlayGeometry()
{
  crosshairOverlay_->setGeometry(vtkWidget_->rect());
  crosshairOverlay_->raise();
}

void SliceView::requestCrosshairRefresh()
{
  if (crosshairRefreshPending_) {
    return;
  }

  crosshairRefreshPending_ = true;
  QTimer::singleShot(0, this, [this]() {
    crosshairRefreshPending_ = false;
    syncOverlayGeometry();
    if (viewer_->GetInput() != nullptr) {
      renderWindow_->Render();
      updateCrosshairOverlay();
    }
  });
}

void SliceView::beginWindowLevelDrag(const QPoint& position)
{
  windowLevelDragging_ = true;
  windowLevelDragStart_ = position;
  if (windowLevelDragCallback_) {
    windowLevelDragCallback_(this, WindowLevelDragPhase::Begin, 0, 0);
  }
}

void SliceView::updateWindowLevelDrag(const QPoint& position)
{
  if (!windowLevelDragging_) {
    return;
  }

  if (windowLevelDragCallback_) {
    windowLevelDragCallback_(
      this,
      WindowLevelDragPhase::Update,
      position.x() - windowLevelDragStart_.x(),
      position.y() - windowLevelDragStart_.y());
  }
}

void SliceView::endWindowLevelDrag(const QPoint& position)
{
  if (!windowLevelDragging_) {
    return;
  }

  windowLevelDragging_ = false;
  if (windowLevelDragCallback_) {
    windowLevelDragCallback_(
      this,
      WindowLevelDragPhase::End,
      position.x() - windowLevelDragStart_.x(),
      position.y() - windowLevelDragStart_.y());
  }
}

void SliceView::updateHuReadout(const QPoint& position)
{
  vtkImageData* image = viewer_->GetInput();
  vtkRenderer* renderer = viewer_->GetRenderer();
  if (image == nullptr || renderer == nullptr || statusMessageCallback_ == nullptr) {
    return;
  }

  double origin[3] = { 0.0, 0.0, 0.0 };
  double spacing[3] = { 1.0, 1.0, 1.0 };
  int extent[6] = { 0, 0, 0, 0, 0, 0 };
  image->GetOrigin(origin);
  image->GetSpacing(spacing);
  image->GetExtent(extent);

  const auto world = [&](int axis, int index) {
    return origin[axis] + spacing[axis] * static_cast<double>(index);
  };

  double referenceWorldPoint[3] = { 0.0, 0.0, 0.0 };
  switch (orientation_) {
    case Orientation::Axial:
      referenceWorldPoint[0] = world(0, (extent[0] + extent[1]) / 2);
      referenceWorldPoint[1] = world(1, (extent[2] + extent[3]) / 2);
      referenceWorldPoint[2] = world(2, currentSlice_);
      break;
    case Orientation::Coronal:
      referenceWorldPoint[0] = world(0, (extent[0] + extent[1]) / 2);
      referenceWorldPoint[1] = world(1, currentSlice_);
      referenceWorldPoint[2] = world(2, (extent[4] + extent[5]) / 2);
      break;
    case Orientation::Sagittal:
      referenceWorldPoint[0] = world(0, currentSlice_);
      referenceWorldPoint[1] = world(1, (extent[2] + extent[3]) / 2);
      referenceWorldPoint[2] = world(2, (extent[4] + extent[5]) / 2);
      break;
  }

  double referenceDisplayPoint[3] = { 0.0, 0.0, 0.0 };
  renderer->SetWorldPoint(
    referenceWorldPoint[0], referenceWorldPoint[1], referenceWorldPoint[2], 1.0);
  renderer->WorldToDisplay();
  renderer->GetDisplayPoint(referenceDisplayPoint);

  renderer->SetDisplayPoint(
    static_cast<double>(position.x()),
    static_cast<double>(vtkWidget_->height() - position.y()),
    referenceDisplayPoint[2]);
  renderer->DisplayToWorld();

  double worldPoint[4] = { 0.0, 0.0, 0.0, 1.0 };
  renderer->GetWorldPoint(worldPoint);
  if (std::abs(worldPoint[3]) < 1e-6) {
    statusMessageCallback_({});
    return;
  }

  const double worldX = worldPoint[0] / worldPoint[3];
  const double worldY = worldPoint[1] / worldPoint[3];
  const double worldZ = worldPoint[2] / worldPoint[3];

  const auto indexFromWorld = [&](int axis, double coordinate) {
    const double spacingValue = spacing[axis];
    if (std::abs(spacingValue) < 1e-6) {
      return 0;
    }
    return static_cast<int>(std::lround((coordinate - origin[axis]) / spacingValue));
  };

  int i = 0;
  int j = 0;
  int k = 0;
  switch (orientation_) {
    case Orientation::Axial:
      i = indexFromWorld(0, worldX);
      j = indexFromWorld(1, worldY);
      k = currentSlice_;
      break;
    case Orientation::Coronal:
      i = indexFromWorld(0, worldX);
      j = currentSlice_;
      k = indexFromWorld(2, worldZ);
      break;
    case Orientation::Sagittal:
      i = currentSlice_;
      j = indexFromWorld(1, worldY);
      k = indexFromWorld(2, worldZ);
      break;
  }

  if (i < extent[0] || i > extent[1] || j < extent[2] || j > extent[3] || k < extent[4] ||
    k > extent[5]) {
    statusMessageCallback_({});
    return;
  }

  const double value = image->GetScalarComponentAsDouble(i, j, k, 0);
  statusMessageCallback_(formatHuReadout(i, j, k, worldX, worldY, worldZ, value));
}

QString SliceView::formatHuReadout(
  int i, int j, int k, double worldX, double worldY, double worldZ, double value) const
{
  QString viewName;
  switch (orientation_) {
    case Orientation::Axial:
      viewName = "Axial";
      break;
    case Orientation::Coronal:
      viewName = "Coronal";
      break;
    case Orientation::Sagittal:
      viewName = "Sagittal";
      break;
  }

  return QString("%1 | HU: %2 | IJK: (%3, %4, %5) | World: (%6, %7, %8)")
    .arg(viewName)
    .arg(static_cast<int>(std::lround(value)))
    .arg(i)
    .arg(j)
    .arg(k)
    .arg(worldX, 0, 'f', 2)
    .arg(worldY, 0, 'f', 2)
    .arg(worldZ, 0, 'f', 2);
}

#include "MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QStringList>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>

#include "dicom/DicomSeriesLoader.h"
#include "viewer/SliceView.h"
#include "viewer/View3D.h"

namespace
{
constexpr double kDefaultWindow = 200.0;
constexpr double kDefaultLevel = 100.0;
constexpr double kMinWindow = 10.0;
constexpr double kMaxWindow = 4000.0;
constexpr double kMinLevel = -1500.0;
constexpr double kMaxLevel = 1500.0;
constexpr double kWindowDragSensitivity = 2.0;
constexpr double kLevelDragSensitivity = 2.0;

QString locateDataDirectory()
{
  const QString currentPath = QDir::currentPath();
  const QString appPath = QCoreApplication::applicationDirPath();

  const QStringList candidates = {
    QDir(currentPath).filePath("data"),
    QDir(appPath).filePath("data"),
    QDir(appPath).filePath("../data"),
    QDir(appPath).filePath("../../data"),
    QDir(appPath).filePath("../../../data")
  };

  for (const QString& candidate : candidates) {
    QDir dir(candidate);
    if (!dir.exists()) {
      continue;
    }

    const QStringList files = dir.entryList(QStringList() << "*.dcm" << "*.DCM", QDir::Files);
    if (!files.isEmpty()) {
      return QFileInfo(dir.absolutePath()).canonicalFilePath();
    }
  }

  return {};
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
  : QMainWindow(parent)
  , pointerToolAction_(nullptr)
  , huToolAction_(nullptr)
  , resetViewAction_(nullptr)
  , axialView_(nullptr)
  , coronalView_(nullptr)
  , sagittalView_(nullptr)
  , view3d_(nullptr)
  , currentWindow_(kDefaultWindow)
  , currentLevel_(kDefaultLevel)
  , dragStartWindow_(kDefaultWindow)
  , dragStartLevel_(kDefaultLevel)
  , applyingWindowLevel_(false)
{
  setWindowTitle("DICOM VTK Viewer");
  resize(1400, 900);

  buildLayout();
  loadInitialSeries();
}

void MainWindow::buildLayout()
{
  auto* fileMenu = menuBar()->addMenu("&File");
  auto* openDirectoryAction = new QAction("Open DICOM Folder...", this);
  connect(openDirectoryAction, &QAction::triggered, this, [this]() { openDirectoryBrowser(); });
  fileMenu->addAction(openDirectoryAction);

  auto* toolBar = addToolBar("Main");
  toolBar->addAction(openDirectoryAction);

  auto* toolActionGroup = new QActionGroup(this);
  toolActionGroup->setExclusive(true);

  pointerToolAction_ = new QAction("Pointer", this);
  pointerToolAction_->setCheckable(true);
  pointerToolAction_->setChecked(true);
  toolActionGroup->addAction(pointerToolAction_);
  toolBar->addAction(pointerToolAction_);

  huToolAction_ = new QAction("HU", this);
  huToolAction_->setCheckable(true);
  toolActionGroup->addAction(huToolAction_);
  toolBar->addAction(huToolAction_);

  resetViewAction_ = new QAction("Reset View", this);
  resetViewAction_->setCheckable(false);
  toolBar->addAction(resetViewAction_);

  auto* central = new QWidget(this);
  auto* grid = new QGridLayout(central);
  grid->setContentsMargins(8, 8, 8, 8);
  grid->setSpacing(8);

  axialView_ = new SliceView("Axial", SliceView::Orientation::Axial, central);
  coronalView_ = new SliceView("Coronal", SliceView::Orientation::Coronal, central);
  sagittalView_ = new SliceView("Sagittal", SliceView::Orientation::Sagittal, central);
  view3d_ = new View3D("3D View", central);

  const auto statusCallback = [this](const QString& message) { showTransientStatusMessage(message); };
  axialView_->setStatusMessageCallback(statusCallback);
  coronalView_->setStatusMessageCallback(statusCallback);
  sagittalView_->setStatusMessageCallback(statusCallback);

  const auto windowLevelCallback =
    [this](SliceView* sourceView, SliceView::WindowLevelDragPhase phase, int deltaX, int deltaY) {
      handleWindowLevelDrag(sourceView, phase, deltaX, deltaY);
  };
  axialView_->setWindowLevelDragCallback(windowLevelCallback);
  coronalView_->setWindowLevelDragCallback(windowLevelCallback);
  sagittalView_->setWindowLevelDragCallback(windowLevelCallback);

  grid->addWidget(axialView_, 0, 0);
  grid->addWidget(coronalView_, 0, 1);
  grid->addWidget(sagittalView_, 1, 0);
  grid->addWidget(view3d_, 1, 1);
  grid->setRowStretch(0, 1);
  grid->setRowStretch(1, 1);
  grid->setColumnStretch(0, 1);
  grid->setColumnStretch(1, 1);

  setCentralWidget(central);
  connect(pointerToolAction_, &QAction::triggered, this, [this]() {
    configureToolMode(SliceView::ToolMode::Pointer);
  });
  connect(huToolAction_, &QAction::triggered, this, [this]() {
    configureToolMode(SliceView::ToolMode::HuReadout);
  });
  connect(resetViewAction_, &QAction::triggered, this, [this]() { resetSliceViews(); });

  configureToolMode(SliceView::ToolMode::Pointer);
  setBaseStatusMessage("Ready");
}

void MainWindow::loadInitialSeries()
{
  const QString dataDir = locateDataDirectory();
  if (dataDir.isEmpty()) {
    setBaseStatusMessage("No DICOM dataset found in data/");
    view3d_->showPlaceholder();
    return;
  }

  loadSeriesFromDirectory(dataDir);
}

bool MainWindow::loadSeriesFromDirectory(const QString& directoryPath)
{
  DicomSeriesLoader loader;
  const ImageVolume loadedVolume = loader.loadFromDirectory(directoryPath.toStdString());

  if (!loadedVolume.isValid()) {
    setBaseStatusMessage("Failed to load DICOM series from " + directoryPath);
    QMessageBox::warning(
      this,
      "Load Failed",
      "The selected folder could not be loaded as a DICOM CT series.");
    view3d_->showPlaceholder();
    return false;
  }

  volume_ = loadedVolume;
  lastDirectory_ = directoryPath;
  setCurrentWindowLevel(kDefaultWindow, kDefaultLevel);

  axialView_->setVolume(volume_);
  coronalView_->setVolume(volume_);
  sagittalView_->setVolume(volume_);
  applyWindowLevelToViews();
  view3d_->setVolume(volume_);

  setBaseStatusMessage("Loaded DICOM series from " + directoryPath);
  return true;
}

void MainWindow::openDirectoryBrowser()
{
  const QString startDirectory = lastDirectory_.isEmpty() ? QDir::currentPath() : lastDirectory_;
  const QString selectedDirectory =
    QFileDialog::getExistingDirectory(this, "Select DICOM Directory", startDirectory);

  if (selectedDirectory.isEmpty()) {
    return;
  }

  loadSeriesFromDirectory(selectedDirectory);
}

void MainWindow::configureToolMode(SliceView::ToolMode toolMode)
{
  axialView_->setToolMode(toolMode);
  coronalView_->setToolMode(toolMode);
  sagittalView_->setToolMode(toolMode);
  statusBar()->showMessage(baseStatusMessage_);
}

void MainWindow::setBaseStatusMessage(const QString& message)
{
  baseStatusMessage_ = message;
  statusBar()->showMessage(baseStatusMessage_);
}

void MainWindow::showTransientStatusMessage(const QString& message)
{
  if (message.isEmpty()) {
    statusBar()->showMessage(baseStatusMessage_);
    return;
  }

  statusBar()->showMessage(message);
}

void MainWindow::handleWindowLevelDrag(
  SliceView* sourceView, SliceView::WindowLevelDragPhase phase, int deltaX, int deltaY)
{
  if (applyingWindowLevel_ || sourceView == nullptr) {
    return;
  }

  if (phase == SliceView::WindowLevelDragPhase::Begin) {
    dragStartWindow_ = currentWindow_;
    dragStartLevel_ = currentLevel_;
    statusBar()->showMessage(formatWindowLevelStatus());
    return;
  }

  setCurrentWindowLevel(
    dragStartWindow_ + static_cast<double>(deltaX) * kWindowDragSensitivity,
    dragStartLevel_ - static_cast<double>(deltaY) * kLevelDragSensitivity);
  applyWindowLevelToViews();
  statusBar()->showMessage(formatWindowLevelStatus());
}

void MainWindow::applyWindowLevelToViews()
{
  applyingWindowLevel_ = true;

  axialView_->setWindowLevel(currentWindow_, currentLevel_);
  coronalView_->setWindowLevel(currentWindow_, currentLevel_);
  sagittalView_->setWindowLevel(currentWindow_, currentLevel_);

  applyingWindowLevel_ = false;
}

void MainWindow::setCurrentWindowLevel(double window, double level)
{
  if (!std::isfinite(window)) {
    window = kDefaultWindow;
  }
  if (!std::isfinite(level)) {
    level = kDefaultLevel;
  }

  currentWindow_ = std::clamp(std::abs(window), kMinWindow, kMaxWindow);
  currentLevel_ = std::clamp(level, kMinLevel, kMaxLevel);
}

QString MainWindow::formatWindowLevelStatus() const
{
  return QString("W/L: %1 / %2")
    .arg(currentWindow_, 0, 'f', 0)
    .arg(currentLevel_, 0, 'f', 0);
}

void MainWindow::resetSliceViews()
{
  axialView_->resetView();
  coronalView_->resetView();
  sagittalView_->resetView();
  statusBar()->showMessage(baseStatusMessage_);
}

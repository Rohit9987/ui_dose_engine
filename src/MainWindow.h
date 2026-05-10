#pragma once

#include <QMainWindow>
#include <QString>

#include "model/ImageVolume.h"
#include "viewer/SliceView.h"

class QAction;
class View3D;

class MainWindow : public QMainWindow
{
public:
  explicit MainWindow(QWidget* parent = nullptr);

private:
  void configureToolMode(SliceView::ToolMode toolMode);
  void setBaseStatusMessage(const QString& message);
  void showTransientStatusMessage(const QString& message);
  void handleWindowLevelDrag(
    SliceView* sourceView, SliceView::WindowLevelDragPhase phase, int deltaX, int deltaY);
  void applyWindowLevelToViews();
  void setCurrentWindowLevel(double window, double level);
  QString formatWindowLevelStatus() const;
  void buildLayout();
  void loadInitialSeries();
  bool loadSeriesFromDirectory(const QString& directoryPath);
  void openDirectoryBrowser();
  void resetSliceViews();

  QAction* pointerToolAction_;
  QAction* huToolAction_;
  QAction* resetViewAction_;
  SliceView* axialView_;
  SliceView* coronalView_;
  SliceView* sagittalView_;
  View3D* view3d_;
  ImageVolume volume_;
  QString lastDirectory_;
  QString baseStatusMessage_;
  double currentWindow_;
  double currentLevel_;
  double dragStartWindow_;
  double dragStartLevel_;
  bool applyingWindowLevel_;
};

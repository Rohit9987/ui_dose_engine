cmake_minimum_required(VERSION 3.16)

project(dicom_vtk_viewer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT VTK_DIR AND EXISTS "/usr/local/lib/cmake/vtk-9.2")
  set(VTK_DIR "/usr/local/lib/cmake/vtk-9.2" CACHE PATH "Path to VTK CMake config")
endif()

find_package(Qt5 REQUIRED COMPONENTS Widgets)
find_package(VTK 9 REQUIRED COMPONENTS
  CommonCore
  CommonColor
  CommonDataModel
  FiltersSources
  GUISupportQt
  InteractionImage
  InteractionStyle
  IOImage
  RenderingCore
  RenderingOpenGL2
  RenderingUI
)

add_executable(${PROJECT_NAME}
  src/main.cpp
  src/MainWindow.h
  src/MainWindow.cpp
  src/dicom/DicomSeriesLoader.h
  src/dicom/DicomSeriesLoader.cpp
  src/model/ImageVolume.h
  src/model/ImageVolume.cpp
  src/viewer/SliceView.h
  src/viewer/SliceView.cpp
  src/viewer/View3D.h
  src/viewer/View3D.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  Qt5::Widgets
  ${VTK_LIBRARIES}
)

vtk_module_autoinit(
  TARGETS ${PROJECT_NAME}
  MODULES ${VTK_LIBRARIES}
)

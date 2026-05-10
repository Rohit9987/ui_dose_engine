#pragma once

#include <vtkImageData.h>
#include <vtkSmartPointer.h>

class ImageVolume
{
public:
  ImageVolume() = default;
  explicit ImageVolume(vtkSmartPointer<vtkImageData> imageData);

  bool isValid() const;
  vtkImageData* imageData() const;

private:
  vtkSmartPointer<vtkImageData> imageData_;
};

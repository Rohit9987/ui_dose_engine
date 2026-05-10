#include "ImageVolume.h"

#include <vtkImageData.h>

ImageVolume::ImageVolume(vtkSmartPointer<vtkImageData> imageData)
  : imageData_(std::move(imageData))
{
}

bool ImageVolume::isValid() const
{
  return imageData_ != nullptr;
}

vtkImageData* ImageVolume::imageData() const
{
  return imageData_;
}

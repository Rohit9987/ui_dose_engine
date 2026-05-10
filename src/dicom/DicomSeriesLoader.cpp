#include "DicomSeriesLoader.h"

#include <vtkDICOMImageReader.h>
#include <vtkImageData.h>
#include <vtkSmartPointer.h>

ImageVolume DicomSeriesLoader::loadFromDirectory(const std::string& directoryPath) const
{
  auto reader = vtkSmartPointer<vtkDICOMImageReader>::New();
  reader->SetDirectoryName(directoryPath.c_str());
  reader->Update();

  vtkImageData* output = reader->GetOutput();
  if (output == nullptr || output->GetDimensions()[2] <= 0) {
    return {};
  }

  auto image = vtkSmartPointer<vtkImageData>::New();
  image->DeepCopy(output);
  return ImageVolume(image);
}

#pragma once

#include <string>

#include "model/ImageVolume.h"

class DicomSeriesLoader
{
public:
  ImageVolume loadFromDirectory(const std::string& directoryPath) const;
};

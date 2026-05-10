# DICOM VTK Viewer

Minimal Qt Widgets + VTK desktop application for loading and displaying a CT DICOM series in four panels:

1. Axial slice
2. Coronal slice
3. Sagittal slice
4. 3D VTK placeholder view

The current implementation is intentionally small and clean so it can be extended later into a radiotherapy review or treatment-planning viewer.

## Requirements

- C++17
- CMake 3.16+
- Qt Widgets
- VTK 9+

This workspace is currently configured for Qt 5 and VTK 9.2.

## Project Layout

```text
.
├── CMakeLists.txt
├── README.md
├── .gitignore
├── data/
├── docs/
└── src/
```

## Build

```bash
cmake -S . -B build
cmake --build build
```

If CMake does not find VTK automatically, point it at the local install:

```bash
cmake -S . -B build -DVTK_DIR=/usr/local/lib/cmake/vtk-9.2
```

## Run

```bash
./build/dicom_vtk_viewer
```

At startup the application looks for a DICOM series in `./data` and nearby paths relative to the executable.
You can also load any other DICOM series directory through `File > Open DICOM Folder...`.

## Current Scope

- Loads a CT DICOM series from a directory
- Displays three orthogonal slice views
- Displays a working VTK 3D renderer with a simple volume bounds placeholder
- Leaves room for future RT structure, dose, beam, and patient-surface modules

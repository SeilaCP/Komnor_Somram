# Komnor_Somram

Komnor_Somram is a Windows C++20 application for scanning regular files and identifying
large files for manual investigation. It does not execute, modify, quarantine, or
delete scanned files.

## Requirements

- C++20 compiler
- CMake 3.20 or newer
- Qt 6 Widgets (required for the GUI build)
- GoogleTest (downloaded automatically when not installed)

## Build

For the Qt 6 MinGW kit installed at `E:\Qt\6.10.3\mingw_64`:

```powershell
cmake -S . -B build-qt -G Ninja `
  -DCMAKE_CXX_COMPILER=E:\Qt\Tools\Tools\mingw1310_64\bin\g++.exe `
  -DCMAKE_PREFIX_PATH=E:\Qt\6.10.3\mingw_64 `
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=E:\Year4\100_possible_thing\Komnor_Somram\build\_deps\googletest-src `
  -DDISKGUARD_BUILD_QT=ON -DBUILD_TESTING=ON
cmake --build build-qt
ctest --test-dir build-qt --output-on-failure
```

To launch the executable outside a Qt-configured shell, deploy its runtime DLLs:

```powershell
E:\Qt\6.10.3\mingw_64\bin\windeployqt.exe build-qt\DiskGuard.exe
```

For the command-line scanner without Qt, configure with
`-DDISKGUARD_BUILD_QT=OFF`.

## Demo Graphic (Ongoing)
<video controls src="public/video.mp4" title="Title"></video>

## Features

- Recursive regular-file scanning
- Full-scan button to include every accessible regular file, regardless of size
- Configurable 50 MB, 100 MB, 500 MB, 1 GB, 2 GB, 5 GB, and 10 GB presets
- Custom size thresholds such as 250 MB or 1.5 GB
- Descending size results
- Transparent Normal, Review, Suspicious, and Unknown assessments
- Permission-safe scanning and cancellation callbacks
- Background scanning with progress and cancellation
- Dashboard, file details, filtering, and disk usage visualizations
- CSV and JSON export


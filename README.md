# DiskGuard

DiskGuard is a Windows C++20 application for scanning regular files and identifying
large files for manual investigation. It does not execute, modify, quarantine, or
delete scanned files.

## Requirements

- C++20 compiler
- CMake 3.20 or newer
- Qt 6 Widgets (optional for the GUI)
- GoogleTest (downloaded automatically when not installed)

## Build

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## Features

- Recursive regular-file scanning
- Configurable 1, 2, 5, and 10 GB thresholds
- Descending size results
- Transparent Normal, Review, Suspicious, and Unknown assessments
- Permission-safe scanning and cancellation callbacks
- Qt 6 GUI enabled automatically when Qt 6 Widgets is available

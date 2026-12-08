# CLAUDE.md — DiskGuard

## 1. Project Overview

**Project:** Komnor_Somram  
**Purpose:** Windows C++ application for scanning large files and analyzing disk usage.

**Technology:**
- C++20
- Qt 6 Widgets
- CMake
- Windows API
- GoogleTest

**Main features:**
- Scan C: drive.
- Find files larger than 1 GB (configurable).
- Extract file metadata.
- Identify files that deserve investigation.
- Display results in a GUI.
- Visualize disk usage.
- Export results to CSV/JSON.

Important: Large files are not automatically unnecessary or malicious. Never automatically delete or modify scanned files.

## 2. Project Structure

```text
DiskGuard/
├── CLAUDE.md
├── README.md
├── CMakeLists.txt
├── .gitignore
│
├── docs/
│   ├── ARCHITECTURE.md
│   └── TESTING.md
│
├── resources/
│   ├── icons/
│   └── styles/
│
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── models/
│   │   ├── scanner/
│   │   ├── analyzer/
│   │   └── utils/
│   │
│   ├── infrastructure/
│   │   ├── database/
│   │   └── export/
│   │
│   └── ui/
│       ├── dashboard/
│       ├── scanner/
│       ├── files/
│       └── charts/
│
├── tests/
│   ├── unit/
│   └── integration/
│
├── build/
└── output/
```

Do not create unnecessary files or folders. Add new files only when they have a clear responsibility.

## 3. Architecture Rules

- `core/`: Scanning, metadata, classification and analysis logic.
- `infrastructure/`: Database and export operations.
- `ui/`: Qt interface and presentation.
- `tests/`: Automated tests.
- `resources/`: Icons and styles.

Rules:
- Keep business logic independent of Qt Widgets.
- Keep UI code separate from scanning logic.
- Use small, reusable classes.
- Avoid duplicate functionality.
- Do not put the entire application in `main.cpp` or `MainWindow.cpp`.

## 4. Coding Standards

- Use modern C++20.
- Use PascalCase for classes.
- Use camelCase for functions and variables.
- Use UPPER_SNAKE_CASE for constants.
- Separate `.h` and `.cpp` files.
- Prefer RAII and smart pointers.
- Use `const` where appropriate.
- Handle filesystem errors.
- Avoid unnecessary dependencies and global variables.

## 5. File Scanning Rules

Default configuration:
- Drive: `C:\`
- Minimum file size: 1 GB.
- Configurable thresholds: 1, 2, 5 and 10 GB.
- Scan regular files recursively.

Requirements:
- Retrieve file size and metadata.
- Sort results by descending size.
- Skip inaccessible files safely.
- Support scan progress and cancellation.
- Keep the GUI responsive using background workers.
- Do not follow directory junctions or symbolic links by default.
- Never execute, modify or delete scanned files.

## 6. File Analysis Rules

Analyze files using transparent heuristic rules.

Possible indicators:
- Executables in temporary folders.
- Unusually large executable files.
- Unknown file types.
- Misleading file extensions.
- Unusual file locations.

Assessment categories:
- Normal
- Review
- Suspicious
- Unknown

Always provide reasons for an assessment.

Never classify a file as malware based only on size, extension or filename.

Never automatically delete, execute or quarantine files.

## 7. GUI Requirements

Use Qt 6 Widgets.

Main sections:

**Dashboard**
- Total disk space.
- Used and free space.
- Number of scanned files.
- Number of large files.
- Files requiring investigation.

**Scanner**
- Drive selection.
- File size threshold.
- Start/stop buttons.
- Progress bar.

**File Explorer**
- File name.
- Size.
- Type.
- Full path.
- Modified date.
- Assessment.

**File Details**
- File metadata.
- File location.
- Optional SHA-256 hash.

**Visualization**
- File type pie chart.
- Largest files bar chart.
- Folder usage chart.

Keep the interface responsive and consistent.

## 8. Testing Rules

Testing is mandatory after every meaningful implementation.

Use GoogleTest.

Test:
- Empty directories.
- Small and large files.
- Nested directories.
- Multiple files.
- Missing paths.
- Permission errors where testable.
- File size calculations.
- File type detection.
- Risk assessment.

Rules:
- Use temporary test directories.
- Never use actual Windows system files as test fixtures.
- Never modify user data during testing.
- Use sparse files or mocked metadata for large-file tests.

Build and test:

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Fix failed tests before continuing.

Never claim a test passed without executing it.

## 9. Development Workflow

For every task:

1. Inspect the existing project.
2. Identify affected files.
3. Explain the implementation plan briefly.
4. Implement only the requested feature.
5. Build the project.
6. Run relevant tests.
7. Fix errors and regressions.
8. Update documentation when necessary.
9. Report the results.

Do not rewrite working code unnecessarily.

Do not implement multiple unrelated features in one task.

## 10. Completion Report

After each task, provide:

```text
Task:
Files created:
Files modified:

Implementation:
- ...

Build:
PASS / FAIL

Tests:
- Test name: PASS / FAIL

Remaining issues:
- ...

Next step:
- ...
```

## 11. Final Development Principles

Prioritize:

1. Correctness.
2. Safety.
3. Simple architecture.
4. Maintainable code.
5. Automated testing.
6. Performance.

Build incrementally. Each feature must compile and pass its relevant tests before moving to the next feature.
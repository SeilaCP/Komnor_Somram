# Architecture

## Core

- `models`: Shared data structures and assessment categories.
- `scanner`: Read-only filesystem traversal and large-file filtering.
- `analyzer`: Transparent heuristic classification.
- `utils`: Reserved for shared pure C++ helpers.

## Infrastructure

`export/ResultExporter` writes scan results in CSV or JSON format.

## UI

Qt 6 Widgets presentation code. `ScanWorker` runs the core scanner away from the
UI thread. `UsageChartsWidget` draws charts from scan results without adding a Qt
Charts dependency. UI code must call core services and must not own filesystem
business rules.

## Safety

DiskGuard never executes or changes scanned files. The scanner skips symbolic links
and follows no junctions through the `symlink_status` check.

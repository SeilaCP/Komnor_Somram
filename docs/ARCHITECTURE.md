# Architecture

## Core

- `models`: Shared data structures and assessment categories.
- `scanner`: Read-only filesystem traversal and large-file filtering.
- `analyzer`: Transparent heuristic classification.
- `utils`: Reserved for shared pure C++ helpers.

## Infrastructure

Reserved for database and CSV/JSON export implementations.

## UI

Qt 6 Widgets presentation code. UI code must call core services and must not own
filesystem business rules.

## Safety

DiskGuard never executes or changes scanned files. The scanner skips symbolic links
and follows no junctions through the `symlink_status` check.

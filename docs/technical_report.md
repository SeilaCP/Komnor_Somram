# Technical Report

## 1. Purpose and Scope

DiskGuard is a read-only Windows disk analysis application. It recursively visits a
selected drive or folder, identifies regular files above a configured size
threshold, produces transparent heuristic assessments, presents the records in a
Qt 6 interface, and exports the findings as CSV or JSON.

DiskGuard never executes, changes, quarantines, or deletes a scanned file. A result
is an investigation hint, not a malware verdict.

## 2. Runtime Architecture

The application has four main layers:

1. **Core models** describe a file and its assessment.
2. **Core scanner** traverses the filesystem and creates large-file records.
3. **Core analyzer** adds file type and assessment information to each record.
4. **Infrastructure export** serializes records to disk.
5. **Qt UI** collects options, runs scanning in a worker thread, and renders results.

The GUI entry point starts `MainWindow`; the Qt-free entry point invokes
`FileScanner` directly and prints basic results to standard output.

## 3. Data Model and Assessment Flow

`FileRecord` is the shared data package sent through the application:

- `path`: complete `std::filesystem::path`.
- `sizeBytes`: size reported by the filesystem.
- `extension`: extension captured during scanning.
- `fileType`: broad category added by `FileAnalyzer`.
- `modifiedTime`: last-write timestamp or an empty timestamp on metadata errors.
- `assessment`: `Normal`, `Review`, `Suspicious`, or `Unknown`.
- `assessmentReasons`: one or more human-readable heuristic explanations.

`AssessmentCategoryName` converts the enum to the text sent to tables and exports.
The initial assessment is `Unknown` in `FileRecord`; analysis replaces or enriches
it according to configured rules.

## 4. Function Connections

### 4.1 Application Entry

`main` reads optional CLI arguments or launches `MainWindow`. In GUI builds,
`MainWindow` owns the presentation and creates a `ScanWorker` when a scan starts.
In CLI builds, `main` sends a root path and byte threshold to `FileScanner::scan`
and prints each returned path and size.

### 4.2 Threshold and Scanning

`MegabytesToBytes` and `GigabytesToBytes` receive size counts and return bytes.
The GUI threshold combo provides 50 MB, 100 MB, 500 MB, 1 GB, 2 GB, 5 GB, and
10 GB presets and accepts custom values such as `250 MB` or `1.5 GB`; the CLI argument path also
uses this helper.

`FileScanner::scan` receives:

- root path;
- minimum size in bytes;
- an optional progress callback;
- an optional cancellation callback.

It sends progress data to the callback as directories and files are visited. It
returns a `std::vector<FileRecord>` containing regular files at or above the
threshold. Results are sorted from largest to smallest. Permission-denied entries
are skipped, and symbolic links and junction-like recursion are not followed.
The Scanner page's “Scan all files” button sends a zero-byte threshold, which
includes all accessible regular files (including empty files) while still
traversing nested directories and applying the same link and permission rules.

The same callback pattern is used by `ScanWorker`: it forwards throttled progress
to Qt signals and forwards the atomic cancellation flag as the cancel callback.
Progress is now reported for both directories and regular files, so the interface
can update while traversal is occurring and while a scan has not yet found a large file.

### 4.3 Background Worker

`ScanWorker` receives immutable scan configuration and a shared atomic cancellation
flag in its constructor. `run` sends those values to `FileScanner::scan`, receives
the candidate records, and then sends each record through `FileAnalyzer::analyze`.

It emits:

- `progressChanged` for UI progress updates;
- `scanCompleted` with final records, files seen, and cancellation state;
- `scanFailed` with an error message.

The main thread receives these signals and updates `MainWindow` state. This keeps
filesystem traversal and analysis away from the Qt event loop.

### 4.4 Heuristic Analysis

`FileAnalyzer::analyze` receives a mutable `FileRecord`. It derives `fileType`,
clears old reasons, lowers extension/path text for comparisons, and assigns the
assessment and reasons.

`detectType` receives the path and returns `Executable`, `Image`, `Video`,
`Archive`, `Document`, `Other`, or `Unknown` from configured extension groups.
The analyzer maps unrecognized extensions to `Unknown`.

Heuristic precedence is:

1. No extension or unrecognized extension sets `Unknown`.
2. An executable in a temporary directory sets `Suspicious`.
3. An executable of at least 500 MB sets `Review`, unless already `Suspicious`.
4. An executable-like extension followed by another extension sets `Review`.
5. No raised concern produces a `Normal` assessment and one explanatory reason.

The file is not sent elsewhere or changed. These rules only mutate the record.

### 4.5 UI Display and Interaction

`MainWindow::startScan` sends the selected root and threshold to `ScanWorker`.
Qt signal callbacks receive progress or completed records back from the worker.
`updateResults` calculates dashboard counts, populates the file table, sends
`records_` to `UsageChartsWidget::setRecords`, and clears old file details.

`updateFileDetails` receives the selected table row, resolves it to a record index,
and renders metadata and assessment reasons in the details browser.

`filterFiles` receives search text and hides table rows that do not match any
visible column. `exportResults` receives the format flag and sends `records_` to
`ResultExporter::writeCsv` or `ResultExporter::writeJson`.

### 4.6 Chart Aggregation

`UsageChartsWidget::setRecords` receives the full record vector and stores a copy
before scheduling a repaint.

`paintEvent` derives three aggregates:

- file size by `fileType`;
- file size by parent folder;
- the eight largest file names.

`collectSizes` receives grouped totals and returns a descending, size-limited
`NamedSize` list. `drawHorizontalBars` receives that list and returns no data; it
draws labels and proportional bars. The pie chart is rendered directly from type
totals.

### 4.7 Export

`ResultExporter::writeCsv` receives a destination path and record vector. It sends
each path, size, type, Unix modification seconds, assessment name, and combined
reasons to the output stream. CSV fields are quoted and escaped.

`writeJson` receives the same inputs and writes a JSON array. It converts the
modified timestamp to Unix seconds or `null`, serializes reasons as a string array,
and escapes JSON-sensitive characters.

Both functions throw `std::system_error`-derived failures when opening or finishing
the output stream fails. The UI catches these exceptions and displays an error
message.

## 5. Call Sequence

```text
main / MainWindow
  -> startScan
  -> ScanWorker::run
  -> FileScanner::scan
     -> progress callback
     -> std::vector<FileRecord>
  -> FileAnalyzer::analyze for each record
     -> detectType
     -> mutable FileRecord assessment/reasons
  -> scanCompleted signal
  -> updateResults
     -> MainWindow table/dashboard
     -> UsageChartsWidget::setRecords
  -> updateFileDetails / filterFiles
  -> exportResults
     -> ResultExporter::writeCsv or writeJson
```

## 6. Safety and Error Handling

- The scanner reports only regular files and skips symlinks.
- Permission-denied traversal is suppressed by
  `directory_options::skip_permission_denied`.
- Missing roots return an empty vector.
- Metadata failures produce an empty or unavailable modification timestamp.
- Cancellation stops iteration and permits partial UI results.
- Analyzer classifications are reversible record mutations and are never
  interpreted as executable verdicts.
- Export writes to a user-selected destination and does not access scanned files.

## 7. Tests

GoogleTest coverage exists for:

- missing and empty directories;
- filtering and descending sorting;
- nested directories;
- cancellation;
- directory and regular-file progress reporting;
- normal, unknown, suspicious, and review assessments;
- misleading executable names;
- CSV and JSON escaping;
- empty JSON output.

Tests use temporary directories and synthetic files; they do not scan or modify
Windows system data.

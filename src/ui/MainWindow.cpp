#include "ui/MainWindow.h"

#include "core/scanner/FileScanner.h"
#include "infrastructure/export/ResultExporter.h"
#include "ui/ScanWorker.h"
#include "ui/UsageChartsWidget.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QAbstractItemView>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStorageInfo>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QThread>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>

#include <chrono>
#include <algorithm>
#include <filesystem>
#include <limits>
#include <system_error>

namespace {

// Receives a filesystem path and returns it converted to a Qt display string.
QString pathToQString(const std::filesystem::path& path)
{
#ifdef _WIN32
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromStdString(path.string());
#endif
}

// Receives a byte count and returns a human-readable B/KB/MB/GB/TB string.
QString formatBytes(std::uint64_t bytes)
{
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int unit = 0;
    while (size >= 1024.0 && unit < 4) {
        size /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(size, 0, 'f', unit == 0 ? 0 : 1)
        .arg(QString::fromLatin1(units[unit]));
}

// Receives a filesystem modification timestamp and returns a formatted local display time.
QString formatModifiedTime(std::filesystem::file_time_type modifiedTime)
{
    if (modifiedTime.time_since_epoch().count() == 0) {
        return "Unavailable";
    }

    const auto systemTime = std::chrono::file_clock::to_sys(modifiedTime);
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
        systemTime.time_since_epoch()).count();
    return QDateTime::fromSecsSinceEpoch(seconds).toString("yyyy-MM-dd hh:mm:ss");
}

bool parseSizeThreshold(const QString& text, std::uint64_t& bytes)
{
    const QString normalized = text.simplified().remove(',');
    const QRegularExpression expression(
        QStringLiteral("^([0-9]+(?:\\.[0-9]+)?)[ ]*(B|KB|MB|GB|TB)?$"),
        QRegularExpression::CaseInsensitiveOption);
    const auto match = expression.match(normalized);
    if (!match.hasMatch()) {
        return false;
    }

    bool validNumber = false;
    const double number = match.captured(1).toDouble(&validNumber);
    if (!validNumber || number <= 0.0) {
        return false;
    }

    const QString unit = match.captured(2).toUpper();
    double multiplier = 1024.0 * 1024.0;
    if (unit.isEmpty() || unit == "MB") {
        multiplier = 1024.0 * 1024.0;
    } else if (unit == "KB") {
        multiplier = 1024.0;
    } else if (unit == "GB") {
        multiplier = 1024.0 * 1024.0 * 1024.0;
    } else if (unit == "TB") {
        multiplier = 1024.0 * 1024.0 * 1024.0 * 1024.0;
    } else if (unit == "B") {
        multiplier = 1.0;
    }

    const double value = number * multiplier;
    if (value > static_cast<double>(std::numeric_limits<std::uint64_t>::max())) {
        return false;
    }
    bytes = static_cast<std::uint64_t>(value);
    return bytes > 0;
}

// Receives a metric title and label reference, and returns a configured dashboard card widget.
QWidget* createMetricCard(const QString& title, QLabel*& valueLabel)
{
    auto* card = new QWidget;
    card->setObjectName("metricCard");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(8);

    auto* titleLabel = new QLabel(title);
    titleLabel->setObjectName("metricTitle");
    valueLabel = new QLabel("0");
    valueLabel->setObjectName("metricValue");
    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    layout->addStretch();
    return card;
}

class FileSizeTableItem final : public QTableWidgetItem {
public:
    explicit FileSizeTableItem(const QString& displayText)
        : QTableWidgetItem(displayText)
    {
    }

    bool operator<(const QTableWidgetItem& other) const override
    {
        return data(Qt::UserRole).toULongLong() <
               other.data(Qt::UserRole).toULongLong();
    }
};

} // namespace

// Receives an optional Qt parent and initializes the complete main window UI.
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    qRegisterMetaType<std::vector<DiskGuard::FileRecord>>();

    setWindowTitle("DiskGuard");
    setMinimumSize(1080, 700);
    resize(1400, 900);
    setStyleSheet(R"(
        QMainWindow { background: #f3f4f6; }
        QWidget { font-family: "Segoe UI"; font-size: 10pt; color: #111827; }
        QTabWidget::pane { border: 0; background: #f3f4f6; }
        QTabBar::tab {
            background: #e5e7eb; padding: 11px 22px; margin-right: 4px;
            border-top-left-radius: 7px; border-top-right-radius: 7px;
        }
        QTabBar::tab:selected { background: #ffffff; color: #1d4ed8; font-weight: 600; }
        QWidget#metricCard, QWidget#panel {
            background: #ffffff; border: 1px solid #e5e7eb; border-radius: 10px;
        }
        QLabel#metricTitle { color: #6b7280; font-size: 9pt; }
        QLabel#metricValue { color: #111827; font-size: 22pt; font-weight: 600; }
        QPushButton {
            border: 0; border-radius: 6px; padding: 9px 16px;
            background: #2563eb; color: white; font-weight: 600;
        }
        QPushButton:hover { background: #1d4ed8; }
        QPushButton:disabled { background: #9ca3af; }
        QPushButton#secondaryButton { background: #e5e7eb; color: #1f2937; }
        QPushButton#secondaryButton:hover { background: #d1d5db; }
        QLineEdit, QComboBox, QTableWidget, QTextBrowser {
            background: white; border: 1px solid #d1d5db; border-radius: 5px;
            padding: 7px;
        }
        QTableWidget { gridline-color: #e5e7eb; }
        QHeaderView::section {
            background: #f9fafb; border: 0; border-bottom: 1px solid #e5e7eb;
            padding: 8px; font-weight: 600;
        }
        QProgressBar {
            background: #e5e7eb; border: 0; border-radius: 5px;
            min-height: 12px; text-align: center;
        }
        QProgressBar::chunk { background: #2563eb; border-radius: 5px; }
    )");

    auto* rootWidget = new QWidget;
    auto* rootLayout = new QVBoxLayout(rootWidget);
    rootLayout->setContentsMargins(22, 18, 22, 18);
    rootLayout->setSpacing(14);

    auto* heading = new QHBoxLayout;
    auto* title = new QLabel("DiskGuard");
    title->setStyleSheet("font-size: 22pt; font-weight: 700;");
    auto* subtitle = new QLabel(
        "Read-only disk usage analysis. Review findings before taking action.");
    subtitle->setStyleSheet("color: #6b7280;");
    auto* headingText = new QVBoxLayout;
    headingText->addWidget(title);
    headingText->addWidget(subtitle);
    heading->addLayout(headingText);
    heading->addStretch();
    rootLayout->addLayout(heading);

    auto* tabs = new QTabWidget;
    tabs->addTab(createDashboardPage(), "Dashboard");
    tabs->addTab(createScannerPage(), "Scanner");
    tabs->addTab(createFilesPage(), "File Explorer");
    tabs->addTab(createVisualizationPage(), "Visualization");
    rootLayout->addWidget(tabs, 1);
    connect(rootPathEdit_, &QLineEdit::textChanged,
            currentLocationValue_, &QLabel::setText);
    currentLocationValue_->setText(rootPathEdit_->text());
    setCentralWidget(rootWidget);

    statusBar()->showMessage("Ready — no files have been scanned.");
    updateDriveStats();
}

// Requests a clean worker stop and waits for the scan thread during window shutdown.
MainWindow::~MainWindow()
{
    if (scanThread_ != nullptr && scanThread_->isRunning()) {
        if (cancelFlag_) {
            cancelFlag_->store(true, std::memory_order_relaxed);
        }
        scanThread_->quit();
        scanThread_->wait();
    }
}

// Creates the dashboard page and sends no data in; widgets read later state through window members.
QWidget* MainWindow::createDashboardPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 16, 4, 4);
    layout->setSpacing(14);

    auto* drivePanel = new QWidget;
    drivePanel->setObjectName("panel");
    auto* driveLayout = new QHBoxLayout(drivePanel);
    driveLayout->setContentsMargins(16, 12, 16, 12);
    auto* driveTitle = new QLabel("Current scan location");
    driveTitle->setStyleSheet("font-weight: 600;");
    currentLocationValue_ = new QLabel("C:\\");
    currentLocationValue_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    driveLayout->addWidget(driveTitle);
    driveLayout->addWidget(currentLocationValue_);
    driveLayout->addStretch();
    auto* openScannerButton = new QPushButton("Open scanner");
    openScannerButton->setObjectName("secondaryButton");
    connect(openScannerButton, &QPushButton::clicked, this, [this] {
        auto* tabs = findChild<QTabWidget*>();
        if (tabs != nullptr) {
            tabs->setCurrentIndex(1);
        }
    });
    driveLayout->addWidget(openScannerButton);
    layout->addWidget(drivePanel);

    auto* metrics = new QGridLayout;
    metrics->setHorizontalSpacing(12);
    metrics->setVerticalSpacing(12);
    metrics->addWidget(createMetricCard("Total disk space", totalSpaceValue_), 0, 0);
    metrics->addWidget(createMetricCard("Used disk space", usedSpaceValue_), 0, 1);
    metrics->addWidget(createMetricCard("Free disk space", freeSpaceValue_), 0, 2);
    metrics->addWidget(createMetricCard("Files scanned", scannedFilesValue_), 1, 0);
    metrics->addWidget(createMetricCard("Large files found", largeFilesValue_), 1, 1);
    metrics->addWidget(createMetricCard("Files to investigate", investigateValue_), 1, 2);
    layout->addLayout(metrics);

    auto* note = new QLabel(
        "Assessments are heuristic indicators, not malware verdicts. "
        "DiskGuard never executes, modifies, or deletes scanned files.");
    note->setWordWrap(true);
    note->setStyleSheet(
        "background:#eff6ff; color:#1e40af; border-radius:8px; padding:14px;");
    layout->addWidget(note);
    layout->addStretch();
    return page;
}

// Creates scan controls and connects user choices to the start, cancel, and location callbacks.
QWidget* MainWindow::createScannerPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 16, 4, 4);
    layout->setSpacing(16);

    auto* locationPanel = new QWidget;
    locationPanel->setObjectName("panel");
    auto* locationLayout = new QVBoxLayout(locationPanel);
    locationLayout->setContentsMargins(18, 16, 18, 16);
    auto* locationTitle = new QLabel("Scan location");
    locationTitle->setStyleSheet("font-size: 13pt; font-weight: 600;");
    locationLayout->addWidget(locationTitle);

    auto* driveRow = new QHBoxLayout;
    driveCombo_ = new QComboBox;
    const QFileInfoList drives = QDir::drives();
    for (const QFileInfo& drive : drives) {
        driveCombo_->addItem(QDir::toNativeSeparators(drive.absoluteFilePath()));
    }
    const int cDrive = driveCombo_->findText("C:\\");
    if (cDrive >= 0) {
        driveCombo_->setCurrentIndex(cDrive);
    }

    rootPathEdit_ = new QLineEdit;
    rootPathEdit_->setPlaceholderText("Choose a drive or folder");
    if (driveCombo_->count() > 0) {
        rootPathEdit_->setText(driveCombo_->currentText());
    } else {
        rootPathEdit_->setText("C:\\");
    }
    auto* browseButton = new QPushButton("Browse…");
    browseButton->setObjectName("secondaryButton");
    driveRow->addWidget(new QLabel("Drive:"));
    driveRow->addWidget(driveCombo_);
    driveRow->addSpacing(12);
    driveRow->addWidget(new QLabel("Folder:"));
    driveRow->addWidget(rootPathEdit_, 1);
    driveRow->addWidget(browseButton);
    locationLayout->addLayout(driveRow);

    auto* thresholdRow = new QHBoxLayout;
    thresholdCombo_ = new QComboBox;
    thresholdCombo_->setEditable(true);
    for (const std::uint64_t gigabytes : {1ULL, 2ULL, 5ULL, 10ULL}) {
        thresholdCombo_->addItem(
            QStringLiteral("%1 GB").arg(gigabytes),
            QVariant::fromValue<qulonglong>(DiskGuard::GigabytesToBytes(gigabytes)));
    }
    for (const std::uint64_t megabytes : {50ULL, 100ULL, 500ULL}) {
        thresholdCombo_->addItem(
            QStringLiteral("%1 MB").arg(megabytes),
            QVariant::fromValue<qulonglong>(DiskGuard::MegabytesToBytes(megabytes)));
    }
    thresholdCombo_->setToolTip(
        "Choose a preset or enter a size such as 50 MB or 1.5 GB.");
    thresholdRow->addWidget(new QLabel("Minimum file size:"));
    thresholdRow->addWidget(thresholdCombo_);
    thresholdRow->addStretch();
    locationLayout->addLayout(thresholdRow);
    layout->addWidget(locationPanel);

    auto* actions = new QHBoxLayout;
    startButton_ = new QPushButton("Start scan");
    allFilesButton_ = new QPushButton("Scan all files");
    allFilesButton_->setObjectName("secondaryButton");
    allFilesButton_->setToolTip(
        "Recursively scan every accessible regular file, regardless of size.");
    stopButton_ = new QPushButton("Stop scan");
    stopButton_->setObjectName("secondaryButton");
    stopButton_->setEnabled(false);
    actions->addWidget(startButton_);
    actions->addWidget(allFilesButton_);
    actions->addWidget(stopButton_);
    actions->addStretch();
    layout->addLayout(actions);

    auto* progressPanel = new QWidget;
    progressPanel->setObjectName("panel");
    auto* progressLayout = new QVBoxLayout(progressPanel);
    progressLayout->setContentsMargins(18, 16, 18, 16);
    scanStatusLabel_ = new QLabel("Ready to scan.");
    scanStatusLabel_->setWordWrap(true);
    progressBar_ = new QProgressBar;
    progressBar_->setRange(0, 1);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(false);
    progressLayout->addWidget(scanStatusLabel_);
    progressLayout->addWidget(progressBar_);
    layout->addWidget(progressPanel);
    layout->addStretch();

    connect(driveCombo_, &QComboBox::currentTextChanged, this,
            [this](const QString& drive) {
                if (!drive.isEmpty()) {
                    rootPathEdit_->setText(drive);
                    updateDriveStats();
                }
            });
    connect(rootPathEdit_, &QLineEdit::editingFinished,
            this, &MainWindow::updateDriveStats);
    connect(rootPathEdit_, &QLineEdit::textChanged, this,
            [this](const QString& text) {
                if (driveCombo_ != nullptr) {
                    const QString root = QDir::toNativeSeparators(text);
                    const int index = driveCombo_->findText(root);
                    if (index >= 0 && driveCombo_->currentIndex() != index) {
                        driveCombo_->setCurrentIndex(index);
                    }
                }
            });
    connect(browseButton, &QPushButton::clicked, this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, "Choose scan folder", rootPathEdit_->text());
        if (!directory.isEmpty()) {
            rootPathEdit_->setText(QDir::toNativeSeparators(directory));
            updateDriveStats();
        }
    });
    connect(startButton_, &QPushButton::clicked, this, &MainWindow::startScan);
    connect(allFilesButton_, &QPushButton::clicked,
            this, &MainWindow::startAllFilesScan);
    connect(stopButton_, &QPushButton::clicked, this, &MainWindow::cancelScan);
    return page;
}

// Creates the file table and details page and connects filtering, selection, and export actions.
QWidget* MainWindow::createFilesPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 16, 4, 4);
    layout->setSpacing(12);

    auto* actions = new QHBoxLayout;
    auto* search = new QLineEdit;
    search->setPlaceholderText("Filter by name, path, type, or assessment…");
    auto* exportCsvButton = new QPushButton("Export CSV");
    auto* exportJsonButton = new QPushButton("Export JSON");
    exportCsvButton->setObjectName("secondaryButton");
    exportJsonButton->setObjectName("secondaryButton");
    actions->addWidget(search, 1);
    actions->addWidget(exportCsvButton);
    actions->addWidget(exportJsonButton);
    layout->addLayout(actions);

    auto* splitter = new QSplitter(Qt::Vertical);
    filesTable_ = new QTableWidget(0, 6);
    filesTable_->setHorizontalHeaderLabels(
        {"Name", "Size", "Type", "Full path", "Modified", "Assessment"});
    filesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    filesTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    filesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    filesTable_->setAlternatingRowColors(true);
    filesTable_->setSortingEnabled(true);
    filesTable_->horizontalHeader()->setStretchLastSection(true);
    filesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    filesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    filesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    filesTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    filesTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    filesTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    splitter->addWidget(filesTable_);

    auto* detailsPanel = new QWidget;
    detailsPanel->setObjectName("panel");
    auto* detailsLayout = new QVBoxLayout(detailsPanel);
    detailsLayout->setContentsMargins(14, 12, 14, 12);
    auto* detailsTitle = new QLabel("File details");
    detailsTitle->setStyleSheet("font-size: 12pt; font-weight: 600;");
    detailsBrowser_ = new QTextBrowser;
    detailsBrowser_->setPlaceholderText("Select a file to view its metadata and assessment reasons.");
    detailsLayout->addWidget(detailsTitle);
    detailsLayout->addWidget(detailsBrowser_);
    splitter->addWidget(detailsPanel);
    splitter->setSizes({500, 180});
    layout->addWidget(splitter, 1);

    connect(filesTable_, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::updateFileDetails);
    connect(search, &QLineEdit::textChanged,
            this, &MainWindow::filterFiles);
    connect(exportCsvButton, &QPushButton::clicked, this,
            [this] { exportResults(false); });
    connect(exportJsonButton, &QPushButton::clicked, this,
            [this] { exportResults(true); });
    return page;
}

// Creates the visualization page and returns a scrollable chart container.
QWidget* MainWindow::createVisualizationPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 16, 4, 4);
    auto* note = new QLabel(
        "Charts summarize only files found above the selected size threshold.");
    note->setStyleSheet("color: #6b7280;");
    layout->addWidget(note);

    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    chartsWidget_ = new UsageChartsWidget;
    scroll->setWidget(chartsWidget_);
    layout->addWidget(scroll, 1);
    return page;
}

// Receives no arguments and starts a worker with the selected root, threshold, and cancellation state.
void MainWindow::startScan()
{
    startScanWithThreshold(false);
}

// Receives no arguments and starts a recursive scan without filtering by file size.
void MainWindow::startAllFilesScan()
{
    startScanWithThreshold(true);
}

// Receives whether to ignore the selected threshold and starts the worker for the selected location.
void MainWindow::startScanWithThreshold(bool includeAllFiles)
{
    if (scanThread_ != nullptr) {
        return;
    }

    const QString selectedPath = rootPathEdit_->text().trimmed();
    if (selectedPath.isEmpty()) {
        QMessageBox::warning(this, "Scan location required",
                             "Choose a drive or folder before starting a scan.");
        return;
    }

    const std::filesystem::path root(selectedPath.toStdWString());
    std::error_code pathError;
    if (!std::filesystem::is_directory(root, pathError) || pathError) {
        QMessageBox::warning(this, "Invalid scan location",
                             "The selected drive or folder cannot be accessed.");
        return;
    }

    std::uint64_t threshold = 0;
    if (!includeAllFiles &&
        !parseSizeThreshold(thresholdCombo_->currentText(), threshold)) {
        QMessageBox::warning(
            this,
            "Invalid file size",
            "Enter a file-size threshold such as 50 MB, 500 MB, 1.5 GB, or 10 GB.");
        return;
    }
    cancelFlag_ = std::make_shared<std::atomic_bool>(false);
    auto* thread = new QThread(this);
    auto* worker = new ScanWorker(root, threshold, cancelFlag_);
    worker->moveToThread(thread);
    scanThread_ = thread;

    connect(thread, &QThread::started, worker, &ScanWorker::run);
    connect(worker, &ScanWorker::progressChanged, this,
            [this](qulonglong filesSeen, const QString& currentPath) {
                scannedFileCount_ = static_cast<std::uint64_t>(filesSeen);
                scannedFilesValue_->setText(QString::number(filesSeen));
                if (!currentPath.isEmpty()) {
                    scanStatusLabel_->setText(
                        QStringLiteral("Scanned %1 files — %2")
                            .arg(filesSeen)
                            .arg(currentPath));
                } else {
                    scanStatusLabel_->setText(
                        QStringLiteral("Scanned %1 files so far…").arg(filesSeen));
                }
            });
    connect(worker, &ScanWorker::scanCompleted, this,
            [this, includeAllFiles](std::vector<DiskGuard::FileRecord> records,
                                    qulonglong filesSeen,
                                    bool cancelled) {
                records_ = std::move(records);
                scannedFileCount_ = static_cast<std::uint64_t>(filesSeen);
                updateResults();
                scanStatusLabel_->setText(
                    cancelled
                        ? QStringLiteral("Scan cancelled. Showing partial results (%1 files).")
                              .arg(records_.size())
                        : (includeAllFiles
                              ? QStringLiteral("Full scan complete. Found %1 files.")
                              : QStringLiteral("Scan complete. Found %1 files above the size threshold."))
                              .arg(records_.size()));
                statusBar()->showMessage(scanStatusLabel_->text());
            });
    connect(worker, &ScanWorker::scanFailed, this,
            [this](const QString& message) {
                scanStatusLabel_->setText("Scan failed.");
                statusBar()->showMessage("Scan failed.");
                QMessageBox::critical(
                    this, "Scan failed",
                    QStringLiteral("DiskGuard could not complete the scan:\n%1")
                        .arg(message));
            });
    connect(worker, &ScanWorker::scanCompleted, thread, &QThread::quit);
    connect(worker, &ScanWorker::scanFailed, thread, &QThread::quit);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, this, [this, thread] {
        if (scanThread_ == thread) {
            scanThread_ = nullptr;
        }
        thread->deleteLater();
        setScanning(false);
    });

    scanStatusLabel_->setText(
        includeAllFiles ? "Starting full scan…" : "Starting scan…");
    statusBar()->showMessage(
        includeAllFiles ? "Scanning all accessible files in the background…"
                        : "Scanning files in the background…");
    setScanning(true);
    thread->start();
}

// Receives no arguments and sets the shared cancellation flag while a scan is running.
void MainWindow::cancelScan()
{
    if (cancelFlag_ && scanThread_ != nullptr) {
        cancelFlag_->store(true, std::memory_order_relaxed);
        scanStatusLabel_->setText("Stopping scan… partial results will be kept.");
        stopButton_->setEnabled(false);
    }
}

// Receives a scanning state and enables or disables controls while updating progress presentation.
void MainWindow::setScanning(bool scanning)
{
    startButton_->setEnabled(!scanning);
    allFilesButton_->setEnabled(!scanning);
    stopButton_->setEnabled(scanning);
    if (scanning) {
        progressBar_->setRange(0, 0);
    } else {
        progressBar_->setRange(0, 1);
        progressBar_->setValue(1);
    }
}

// Reads the selected storage location and updates the dashboard disk-space labels.
void MainWindow::updateDriveStats()
{
    if (rootPathEdit_ == nullptr) {
        return;
    }

    const QStorageInfo storage(rootPathEdit_->text());
    if (!storage.isValid() || !storage.isReady() || storage.bytesTotal() < 0) {
        totalSpaceValue_->setText("Unavailable");
        usedSpaceValue_->setText("Unavailable");
        freeSpaceValue_->setText("Unavailable");
        return;
    }

    const auto total = static_cast<std::uint64_t>(storage.bytesTotal());
    const auto free = static_cast<std::uint64_t>(
        std::max<qint64>(0, storage.bytesFree()));
    const auto used = total > free ? total - free : 0;
    totalSpaceValue_->setText(formatBytes(total));
    usedSpaceValue_->setText(formatBytes(used));
    freeSpaceValue_->setText(formatBytes(free));
}

// Receives no arguments and renders the current records into metrics, the table, charts, and details.
void MainWindow::updateResults()
{
    largeFilesValue_->setText(QString::number(records_.size()));
    scannedFilesValue_->setText(QString::number(scannedFileCount_));

    std::size_t investigateCount = 0;
    for (const auto& record : records_) {
        if (record.assessment == DiskGuard::AssessmentCategory::Review ||
            record.assessment == DiskGuard::AssessmentCategory::Suspicious ||
            record.assessment == DiskGuard::AssessmentCategory::Unknown) {
            ++investigateCount;
        }
    }
    investigateValue_->setText(QString::number(investigateCount));

    filesTable_->setSortingEnabled(false);
    filesTable_->clearContents();
    filesTable_->setRowCount(static_cast<int>(records_.size()));
    for (std::size_t index = 0; index < records_.size(); ++index) {
        const auto& record = records_[index];
        const int row = static_cast<int>(index);
        auto* nameItem = new QTableWidgetItem(pathToQString(record.path.filename()));
        nameItem->setData(Qt::UserRole, static_cast<qulonglong>(index));
        filesTable_->setItem(row, 0, nameItem);
        auto* sizeItem = new FileSizeTableItem(formatBytes(record.sizeBytes));
        sizeItem->setData(Qt::UserRole,
                          QVariant::fromValue<qulonglong>(record.sizeBytes));
        filesTable_->setItem(row, 1, sizeItem);
        filesTable_->setItem(row, 2,
                             new QTableWidgetItem(QString::fromStdString(record.fileType)));
        filesTable_->setItem(row, 3,
                             new QTableWidgetItem(pathToQString(record.path)));
        filesTable_->setItem(row, 4,
                             new QTableWidgetItem(formatModifiedTime(record.modifiedTime)));
        filesTable_->setItem(
            row, 5,
            new QTableWidgetItem(
                QString::fromLatin1(DiskGuard::AssessmentCategoryName(record.assessment))));
    }
    filesTable_->setSortingEnabled(true);
    filesTable_->sortItems(1, Qt::DescendingOrder);
    chartsWidget_->setRecords(records_);
    detailsBrowser_->clear();
    updateDriveStats();
}

// Reads the selected table row and returns its metadata and assessment reasons in the details panel.
void MainWindow::updateFileDetails()
{
    const int row = filesTable_->currentRow();
    if (row < 0 || filesTable_->item(row, 0) == nullptr) {
        detailsBrowser_->clear();
        return;
    }

    const auto index = filesTable_->item(row, 0)->data(Qt::UserRole).toULongLong();
    if (index >= records_.size()) {
        detailsBrowser_->clear();
        return;
    }
    const auto& record = records_[static_cast<std::size_t>(index)];
    QString details = QStringLiteral(
        "<b>Name:</b> %1<br>"
        "<b>Path:</b> %2<br>"
        "<b>Size:</b> %3 (%4 bytes)<br>"
        "<b>Type:</b> %5<br>"
        "<b>Modified:</b> %6<br>"
        "<b>Assessment:</b> %7<br><br>"
        "<b>Reasons:</b><ul>")
        .arg(pathToQString(record.path.filename()).toHtmlEscaped(),
             pathToQString(record.path).toHtmlEscaped(),
             formatBytes(record.sizeBytes),
             QString::number(record.sizeBytes),
             QString::fromStdString(record.fileType).toHtmlEscaped(),
             formatModifiedTime(record.modifiedTime),
             QString::fromLatin1(
                 DiskGuard::AssessmentCategoryName(record.assessment)));
    for (const auto& reason : record.assessmentReasons) {
        details += QStringLiteral("<li>%1</li>")
            .arg(QString::fromStdString(reason).toHtmlEscaped());
    }
    details += "</ul>";
    detailsBrowser_->setHtml(details);
}

// Receives a filter text and hides table rows that do not match it.
void MainWindow::filterFiles(const QString& filter)
{
    const QString needle = filter.trimmed();
    for (int row = 0; row < filesTable_->rowCount(); ++row) {
        bool matches = needle.isEmpty();
        for (int column = 0; !matches && column < filesTable_->columnCount(); ++column) {
            const auto* item = filesTable_->item(row, column);
            matches = item != nullptr &&
                item->text().contains(needle, Qt::CaseInsensitive);
        }
        filesTable_->setRowHidden(row, !matches);
    }
}

// Receives a CSV/JSON format flag and exports the current records through the core exporter.
void MainWindow::exportResults(bool json)
{
    if (records_.empty()) {
        QMessageBox::information(this, "No results",
                                 "Run a scan before exporting results.");
        return;
    }

    const QString extension = json ? "json" : "csv";
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        json ? "Export results as JSON" : "Export results as CSV",
        QStringLiteral("diskguard-results.%1").arg(extension),
        json ? "JSON files (*.json)" : "CSV files (*.csv)");
    if (fileName.isEmpty()) {
        return;
    }

    try {
        const DiskGuard::ResultExporter exporter;
        const std::filesystem::path destination(fileName.toStdWString());
        if (json) {
            exporter.writeJson(destination, records_);
        } else {
            exporter.writeCsv(destination, records_);
        }
        statusBar()->showMessage(
            QStringLiteral("Exported %1 results to %2")
                .arg(records_.size())
                .arg(fileName),
            6000);
    } catch (const std::exception& exception) {
        QMessageBox::critical(
            this, "Export failed",
            QStringLiteral("Could not save the export:\n%1")
                .arg(QString::fromLocal8Bit(exception.what())));
    }
}

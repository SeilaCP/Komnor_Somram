#pragma once

#include "core/models/FileRecord.h"

#include <QMainWindow>

#include <atomic>
#include <memory>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QTextBrowser;
class QThread;
class UsageChartsWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    QWidget* createDashboardPage();
    QWidget* createScannerPage();
    QWidget* createFilesPage();
    QWidget* createVisualizationPage();
    void startScan();
    void startAllFilesScan();
    void startScanWithThreshold(bool includeAllFiles);
    void cancelScan();
    void updateDriveStats();
    void updateResults();
    void updateFileDetails();
    void filterFiles(const QString& filter);
    void exportResults(bool json);
    void setScanning(bool scanning);

    QComboBox* driveCombo_ = nullptr;
    QComboBox* thresholdCombo_ = nullptr;
    QLineEdit* rootPathEdit_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* allFilesButton_ = nullptr;
    QPushButton* stopButton_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QLabel* scanStatusLabel_ = nullptr;
    QLabel* totalSpaceValue_ = nullptr;
    QLabel* usedSpaceValue_ = nullptr;
    QLabel* freeSpaceValue_ = nullptr;
    QLabel* scannedFilesValue_ = nullptr;
    QLabel* largeFilesValue_ = nullptr;
    QLabel* investigateValue_ = nullptr;
    QLabel* currentLocationValue_ = nullptr;
    QTableWidget* filesTable_ = nullptr;
    QTextBrowser* detailsBrowser_ = nullptr;
    UsageChartsWidget* chartsWidget_ = nullptr;
    QThread* scanThread_ = nullptr;
    std::shared_ptr<std::atomic_bool> cancelFlag_;
    std::vector<DiskGuard::FileRecord> records_;
    std::uint64_t scannedFileCount_ = 0;
};

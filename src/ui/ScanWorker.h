#pragma once

#include "core/models/FileRecord.h"

#include <QMetaType>
#include <QObject>

#include <atomic>
#include <filesystem>
#include <memory>
#include <vector>

class ScanWorker : public QObject {
    Q_OBJECT

public:
    // Receives the scan location, threshold, and shared cancellation flag.
    ScanWorker(std::filesystem::path root,
               std::uint64_t minimumSizeBytes,
               std::shared_ptr<std::atomic_bool> cancelFlag);

public slots:
    // Receives no direct input and sends progress, completion, or failure through Qt signals.
    void run();

signals:
    void progressChanged(qulonglong filesSeen, const QString& currentPath);
    void scanFailed(const QString& message);
    void scanCompleted(std::vector<DiskGuard::FileRecord> records,
                       qulonglong filesSeen,
                       bool cancelled);

private:
    std::filesystem::path root_;
    std::uint64_t minimumSizeBytes_;
    std::shared_ptr<std::atomic_bool> cancelFlag_;
};

Q_DECLARE_METATYPE(std::vector<DiskGuard::FileRecord>)

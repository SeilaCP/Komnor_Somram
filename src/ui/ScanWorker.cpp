#include "ui/ScanWorker.h"

#include "core/analyzer/FileAnalyzer.h"
#include "core/scanner/FileScanner.h"

#include <chrono>
#include <exception>

namespace {

// Receives a filesystem path and returns it converted to a Qt string.
QString pathToQString(const std::filesystem::path& path)
{
#ifdef _WIN32
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromStdString(path.string());
#endif
}

} // namespace

// Receives the scan location, size threshold, and shared cancellation flag for later worker execution.
ScanWorker::ScanWorker(std::filesystem::path root,
                       std::uint64_t minimumSizeBytes,
                       std::shared_ptr<std::atomic_bool> cancelFlag)
    : root_(std::move(root)),
      minimumSizeBytes_(minimumSizeBytes),
      cancelFlag_(std::move(cancelFlag))
{
}

// Receives no direct arguments and sends progress, failure, or completed records back through Qt signals.
void ScanWorker::run()
{
    try {
        DiskGuard::FileScanner scanner;
        std::uint64_t filesSeen = 0;
        auto lastProgressUpdate = std::chrono::steady_clock::now();

        auto results = scanner.scan(
            root_,
            minimumSizeBytes_,
            [this, &filesSeen, &lastProgressUpdate](
                std::uint64_t, std::uint64_t seen, const std::filesystem::path& path) {
                filesSeen = seen;
                const auto now = std::chrono::steady_clock::now();
                if (now - lastProgressUpdate >= std::chrono::milliseconds(150)) {
                    emit progressChanged(static_cast<qulonglong>(filesSeen),
                                         pathToQString(path));
                    lastProgressUpdate = now;
                }
            },
            [this] {
                return cancelFlag_->load(std::memory_order_relaxed);
            });

        emit progressChanged(static_cast<qulonglong>(filesSeen), QString{});

        DiskGuard::FileAnalyzer analyzer;
        for (auto& record : results) {
            analyzer.analyze(record);
        }

        emit scanCompleted(std::move(results),
                           static_cast<qulonglong>(filesSeen),
                           cancelFlag_->load(std::memory_order_relaxed));
    } catch (const std::exception& exception) {
        emit scanFailed(QString::fromLocal8Bit(exception.what()));
    }
}

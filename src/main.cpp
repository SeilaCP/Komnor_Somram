#include "core/scanner/FileScanner.h"

#ifdef DISKGUARD_QT_AVAILABLE
#include "ui/MainWindow.h"

#include <QApplication>
#endif

#include <filesystem>
#include <iostream>

// Receives process arguments and starts the Qt GUI or a minimal command-line scan.
int main(int argumentCount, char* argumentValues[])
{
#ifdef DISKGUARD_QT_AVAILABLE
    QApplication application(argumentCount, argumentValues);
    MainWindow window;
    window.show();
    return application.exec();
#else
    const std::filesystem::path root =
        argumentCount > 1 ? std::filesystem::path(argumentValues[1]) : "C:\\";
    const DiskGuard::FileScanner scanner;
    const auto records = scanner.scan(
        root,
        argumentCount > 2 ? std::stoull(argumentValues[2]) : DiskGuard::GigabytesToBytes(1),
        [](std::uint64_t, std::uint64_t, const std::filesystem::path&) {},
        [] { return false; });

    std::cout << "DiskGuard found " << records.size()
              << " large files under " << root.string() << "\n";
    for (const auto& record : records) {
        std::cout << record.sizeBytes << "\t" << record.path.string() << "\n";
    }
    return 0;
#endif
}

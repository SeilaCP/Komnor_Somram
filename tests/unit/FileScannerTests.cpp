#include "core/scanner/FileScanner.h"

#include <gtest/gtest.h>

#include <atomic>
#include <cstdlib>
#include <fstream>

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory()
        : path(std::filesystem::temp_directory_path() /
               ("diskguard_scanner_" + std::to_string(std::rand())))
    {
        std::filesystem::create_directories(path);
    }

    ~TemporaryDirectory()
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }

    std::filesystem::path path;
};

void writeFile(const std::filesystem::path& path, std::size_t bytes)
{
    std::ofstream stream(path, std::ios::binary);
    stream.write(std::string(bytes, 'x').c_str(),
                 static_cast<std::streamsize>(bytes));
}

} // namespace

TEST(FileScannerTests, ReturnsEmptyForMissingPath)
{
    DiskGuard::FileScanner scanner;
    const auto results = scanner.scan(
        std::filesystem::temp_directory_path() / "diskguard_missing_path",
        1024);
    EXPECT_TRUE(results.empty());
}

TEST(FileScannerTests, FiltersSmallFilesAndSortsDescending)
{
    TemporaryDirectory temporary;
    writeFile(temporary.path / "small.txt", 10);
    writeFile(temporary.path / "medium.txt", 100);
    writeFile(temporary.path / "large.txt", 300);

    DiskGuard::FileScanner scanner;
    const auto results = scanner.scan(temporary.path, 50);

    ASSERT_EQ(results.size(), 2);
    EXPECT_EQ(results[0].path.filename().string(), "large.txt");
    EXPECT_EQ(results[1].path.filename().string(), "medium.txt");
}

TEST(FileScannerTests, RecursesIntoNestedDirectories)
{
    TemporaryDirectory temporary;
    const auto nested = temporary.path / "nested";
    std::filesystem::create_directories(nested);
    writeFile(nested / "nested.bin", 200);

    DiskGuard::FileScanner scanner;
    const auto results = scanner.scan(temporary.path, 100);

    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].path, nested / "nested.bin");
}

TEST(FileScannerTests, CancellationStopsScan)
{
    TemporaryDirectory temporary;
    writeFile(temporary.path / "cancel.bin", 100);

    DiskGuard::FileScanner scanner;
    const auto results = scanner.scan(
        temporary.path,
        1,
        {},
        [] { return true; });

    EXPECT_TRUE(results.empty());
}

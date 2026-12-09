#include "infrastructure/export/ResultExporter.h"

#include <gtest/gtest.h>

#include <chrono>
#include <fstream>
#include <iterator>
#include <string>

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory()
        : path(std::filesystem::temp_directory_path() /
               ("diskguard_export_" +
                std::to_string(std::chrono::steady_clock::now()
                                   .time_since_epoch().count())))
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

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

DiskGuard::FileRecord makeRecord()
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Temp\\report, \"final\".txt";
    record.sizeBytes = 1234;
    record.fileType = "Document";
    record.assessment = DiskGuard::AssessmentCategory::Review;
    record.assessmentReasons = {"Name contains \"quotes\" and a comma, safely."};
    return record;
}

} // namespace

TEST(ResultExporterTests, CsvEscapesFieldsAndWritesAssessment)
{
    TemporaryDirectory temporary;
    const auto destination = temporary.path / "results.csv";

    DiskGuard::ResultExporter exporter;
    exporter.writeCsv(destination, {makeRecord()});

    const std::string output = readFile(destination);
    EXPECT_NE(output.find("\"C:\\Temp\\report, \"\"final\"\".txt\""),
              std::string::npos);
    EXPECT_NE(output.find("\"Name contains \"\"quotes\"\" and a comma, safely.\""),
              std::string::npos);
    EXPECT_NE(output.find("\"Review\""), std::string::npos);
}

TEST(ResultExporterTests, JsonEscapesStringsAndWritesReasonArray)
{
    TemporaryDirectory temporary;
    const auto destination = temporary.path / "results.json";

    DiskGuard::ResultExporter exporter;
    exporter.writeJson(destination, {makeRecord()});

    const std::string output = readFile(destination);
    EXPECT_NE(output.find("\"path\": \"C:\\\\Temp\\\\report, \\\"final\\\".txt\""),
              std::string::npos);
    EXPECT_NE(output.find("\"reasons\": [\"Name contains \\\"quotes\\\" and a comma, safely.\"]"),
              std::string::npos);
}

TEST(ResultExporterTests, WritesEmptyJsonArray)
{
    TemporaryDirectory temporary;
    const auto destination = temporary.path / "empty.json";

    DiskGuard::ResultExporter exporter;
    exporter.writeJson(destination, {});

    EXPECT_EQ(readFile(destination), "[\n]\n");
}

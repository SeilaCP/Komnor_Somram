#include "core/analyzer/FileAnalyzer.h"
#include "core/models/FileRecord.h"

#include <gtest/gtest.h>

TEST(FileAnalyzerTests, NormalFileHasReason)
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Documents\\report.pdf";
    record.extension = ".pdf";
    record.sizeBytes = 1024;

    DiskGuard::FileAnalyzer analyzer;
    analyzer.analyze(record);

    EXPECT_EQ(record.assessment, DiskGuard::AssessmentCategory::Normal);
    EXPECT_FALSE(record.assessmentReasons.empty());
}

TEST(FileAnalyzerTests, UnrecognizedExtensionIsMarkedUnknown)
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Documents\\unknown.customtype";
    record.extension = ".customtype";
    record.sizeBytes = 1024;

    DiskGuard::FileAnalyzer analyzer;
    analyzer.analyze(record);

    EXPECT_EQ(record.fileType, "Other");
    EXPECT_EQ(record.assessment, DiskGuard::AssessmentCategory::Unknown);
    ASSERT_EQ(record.assessmentReasons.size(), 1);
}

TEST(FileAnalyzerTests, ExecutableInTemporaryDirectoryIsSuspicious)
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Users\\Test\\AppData\\Local\\Temp\\setup.exe";
    record.extension = ".exe";
    record.sizeBytes = 1024;

    DiskGuard::FileAnalyzer analyzer;
    analyzer.analyze(record);

    EXPECT_EQ(record.assessment, DiskGuard::AssessmentCategory::Suspicious);
}

TEST(FileAnalyzerTests, LargeExecutableNeedsReview)
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Tools\\large.exe";
    record.extension = ".exe";
    record.sizeBytes = 600ULL * 1024ULL * 1024ULL;

    DiskGuard::FileAnalyzer analyzer;
    analyzer.analyze(record);

    EXPECT_EQ(record.assessment, DiskGuard::AssessmentCategory::Review);
}

TEST(FileAnalyzerTests, MisleadingExecutableNameNeedsReview)
{
    DiskGuard::FileRecord record;
    record.path = "C:\\Downloads\\invoice.exe.txt";
    record.extension = ".txt";
    record.sizeBytes = 1024;

    DiskGuard::FileAnalyzer analyzer;
    analyzer.analyze(record);

    EXPECT_EQ(record.assessment, DiskGuard::AssessmentCategory::Review);
}

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace DiskGuard {

enum class AssessmentCategory {
    Normal,
    Review,
    Suspicious,
    Unknown
};

struct FileRecord {
    std::filesystem::path path;
    std::uint64_t sizeBytes = 0;
    std::string extension;
    std::string fileType = "Unknown";
    std::filesystem::file_time_type modifiedTime;
    AssessmentCategory assessment = AssessmentCategory::Unknown;
    std::vector<std::string> assessmentReasons;
};

// Receives an assessment category and returns its display-name text.
const char* AssessmentCategoryName(AssessmentCategory category) noexcept;

} // namespace DiskGuard

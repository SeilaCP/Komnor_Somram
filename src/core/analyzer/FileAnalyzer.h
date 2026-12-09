#pragma once

#include "core/models/FileRecord.h"

#include <filesystem>

namespace DiskGuard {

class FileAnalyzer {
public:
    // Receives a mutable record and updates its type, assessment, and reasons.
    void analyze(FileRecord& record) const;

private:
    static std::string detectType(const std::filesystem::path& path);
};

} // namespace DiskGuard

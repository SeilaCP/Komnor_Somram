#pragma once

#include "core/models/FileRecord.h"

#include <filesystem>
#include <vector>

namespace DiskGuard {

class ResultExporter {
public:
    // Receives a destination and records; writes the records as escaped CSV.
    void writeCsv(const std::filesystem::path& destination,
                  const std::vector<FileRecord>& records) const;
    // Receives a destination and records; writes the records as an escaped JSON array.
    void writeJson(const std::filesystem::path& destination,
                   const std::vector<FileRecord>& records) const;
};

} // namespace DiskGuard

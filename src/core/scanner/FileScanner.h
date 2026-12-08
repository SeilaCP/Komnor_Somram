#pragma once

#include "core/models/FileRecord.h"

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <vector>

namespace DiskGuard {

class FileScanner {
public:
    using ProgressCallback = std::function<void(std::uint64_t directoriesVisited,
                                                std::uint64_t filesSeen,
                                                const std::filesystem::path& currentPath)>;
    using CancelCallback = std::function<bool()>;

    std::vector<FileRecord> scan(const std::filesystem::path& root,
                                 std::uint64_t minimumSizeBytes,
                                 const ProgressCallback& progress = {},
                                 const CancelCallback& cancel = {}) const;
};

std::uint64_t GigabytesToBytes(std::uint64_t gigabytes);

} // namespace DiskGuard

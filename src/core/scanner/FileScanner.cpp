#include "core/scanner/FileScanner.h"

#include <algorithm>
#include <system_error>

namespace DiskGuard {

std::uint64_t GigabytesToBytes(std::uint64_t gigabytes)
{
    return gigabytes * 1024ULL * 1024ULL * 1024ULL;
}

std::vector<FileRecord> FileScanner::scan(const std::filesystem::path& root,
                                          std::uint64_t minimumSizeBytes,
                                          const ProgressCallback& progress,
                                          const CancelCallback& cancel) const
{
    std::vector<FileRecord> results;
    std::uint64_t directoriesVisited = 0;
    std::uint64_t filesSeen = 0;
    std::error_code error;

    if (!std::filesystem::is_directory(root, error) || error) {
        return results;
    }

    std::filesystem::recursive_directory_iterator iterator(
        root,
        std::filesystem::directory_options::skip_permission_denied,
        error);
    const std::filesystem::recursive_directory_iterator end;

    while (!error && iterator != end) {
        if (cancel && cancel()) {
            break;
        }

        const std::filesystem::directory_entry& entry = *iterator;
        ++directoriesVisited;

        std::error_code statusError;
        const std::filesystem::file_status status = entry.symlink_status(statusError);
        if (!statusError) {
            if (std::filesystem::is_symlink(status)) {
                iterator.disable_recursion_pending();
            } else if (std::filesystem::is_regular_file(status)) {
                ++filesSeen;

                std::error_code sizeError;
                const std::uint64_t size = entry.file_size(sizeError);
                if (!sizeError && size >= minimumSizeBytes) {
                    std::error_code timeError;
                    const auto modifiedTime = entry.last_write_time(timeError);

                    FileRecord record;
                    record.path = entry.path();
                    record.sizeBytes = size;
                    record.extension = entry.path().extension().string();
                    record.modifiedTime = timeError
                        ? std::filesystem::file_time_type{}
                        : modifiedTime;
                    results.push_back(std::move(record));
                }

                if (progress) {
                    progress(directoriesVisited, filesSeen, entry.path());
                }
            } 
        }

        iterator.increment(error);
        if (error) {
            error.clear();
        }
    }

    std::sort(results.begin(), results.end(), [](const FileRecord& left,
                                                  const FileRecord& right) {
        return left.sizeBytes > right.sizeBytes;
    });
    return results;
}

} // namespace DiskGuard

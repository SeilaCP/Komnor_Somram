#include "core/scanner/FileScanner.h"

#include <algorithm>
#include <cstdio>
#include <system_error>

using namespace std;
namespace fs = filesystem;

namespace DiskGuard {

// Receives a gigabyte count and returns the corresponding byte threshold.
uint64_t GigabytesToBytes(uint64_t gigabytes)
{
    return gigabytes * 1024ULL * 1024ULL * 1024ULL;
}

// Receives a megabyte count and returns the corresponding byte threshold.
uint64_t MegabytesToBytes(uint64_t megabytes)
{
    return megabytes * 1024ULL * 1024ULL;
}

// Receives a root path and minimum size, then returns matching regular files in descending size order.
vector<FileRecord> FileScanner::scan(const fs::path& root,
                                          uint64_t minimumSizeBytes,
                                          const ProgressCallback& progress,
                                          const CancelCallback& cancel) const
{
    vector<FileRecord> results;
    uint64_t directoriesVisited = 0;
    uint64_t filesSeen = 0;
    error_code error;

    if (!fs::is_directory(root, error) || error) {
        return results;
    }

    fs::recursive_directory_iterator iterator(
        root,
        fs::directory_options::skip_permission_denied,
        error);
    const fs::recursive_directory_iterator end;

    while (!error && iterator != end) {
        if (cancel && cancel()) {
            break;
        }

        const fs::directory_entry& entry = *iterator;

        error_code statusError;
        const fs::file_status status = entry.symlink_status(statusError);
        if (!statusError) {
            if (fs::is_directory(status)) {
                ++directoriesVisited;
                if (progress) {
                    progress(directoriesVisited, filesSeen, entry.path());
                }
            } else if (fs::is_symlink(status)) {
                iterator.disable_recursion_pending();
                if (progress) {
                    progress(directoriesVisited, filesSeen, entry.path());
                }
            } else if (fs::is_regular_file(status)) {
                ++filesSeen;

                error_code sizeError;
                const uint64_t size = entry.file_size(sizeError);
                if (!sizeError && size >= minimumSizeBytes) {
                    error_code timeError;
                    const auto modifiedTime = entry.last_write_time(timeError);

                    FileRecord record;
                    record.path = entry.path();
                    record.sizeBytes = size;
                    record.extension = entry.path().extension().string();
                    record.modifiedTime = timeError
                        ? fs::file_time_type{}
                        : modifiedTime;
                    results.push_back(move(record));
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

    sort(results.begin(), results.end(), [](const FileRecord& left,
                                            const FileRecord& right) {
        return left.sizeBytes > right.sizeBytes;
    });
    return results;
}

} // namespace DiskGuard

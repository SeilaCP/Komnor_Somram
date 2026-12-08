#include "core/models/FileRecord.h"

namespace DiskGuard {

const char* AssessmentCategoryName(AssessmentCategory category) noexcept
{
    switch (category) {
    case AssessmentCategory::Normal:
        return "Normal";
    case AssessmentCategory::Review:
        return "Review";
    case AssessmentCategory::Suspicious:
        return "Suspicious";
    case AssessmentCategory::Unknown:
        return "Unknown";
    }
    return "Unknown";
}

} // namespace DiskGuard

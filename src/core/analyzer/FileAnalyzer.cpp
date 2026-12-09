#include "core/analyzer/FileAnalyzer.h"

#include <algorithm>
#include <cctype>

namespace DiskGuard {

namespace {

// Receives text and returns a lowercase copy for case-insensitive comparisons.
std::string lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    return value;
}

// Receives an extension and returns true when it belongs to the executable-like rule set.
bool isExecutableExtension(const std::string& extension)
{
    const std::string value = lowercase(extension);
    return value == ".exe" || value == ".dll" || value == ".msi" ||
           value == ".bat" || value == ".cmd" || value == ".ps1";
}

} // namespace

// Receives a mutable file record and updates its type, assessment, and human-readable reasons.
void FileAnalyzer::analyze(FileRecord& record) const
{
    record.assessment = AssessmentCategory::Normal;
    record.assessmentReasons.clear();
    record.fileType = detectType(record.path);

    const std::string extension = lowercase(record.extension);
    const std::string path = lowercase(record.path.string());

    if (extension.empty()) {
        record.assessment = AssessmentCategory::Unknown;
        record.assessmentReasons.emplace_back("The file has no extension.");
    } else if (record.fileType == "Other") {
        record.assessment = AssessmentCategory::Unknown;
        record.assessmentReasons.emplace_back(
            "The file extension is not recognized by the configured type rules.");
    }

    const bool temporaryLocation =
        path.find("\\temp\\") != std::string::npos ||
        path.find("\\tmp\\") != std::string::npos ||
        path.find("\\appdata\\local\\temp\\") != std::string::npos ||
        path.find("/tmp/") != std::string::npos;

    if (isExecutableExtension(extension) && temporaryLocation) {
        record.assessment = AssessmentCategory::Suspicious;
        record.assessmentReasons.emplace_back(
            "An executable type is located in a temporary directory.");
    }

    if (isExecutableExtension(extension) && record.sizeBytes >= 500ULL * 1024ULL * 1024ULL) {
        if (record.assessment != AssessmentCategory::Suspicious) {
            record.assessment = AssessmentCategory::Review;
        }
        record.assessmentReasons.emplace_back(
            "This executable is unusually large and deserves manual review.");
    }

    const std::string fileName = lowercase(record.path.filename().string());
    if (fileName.find(".exe.") != std::string::npos ||
        fileName.find(".dll.") != std::string::npos ||
        fileName.find(".msi.") != std::string::npos) {
        record.assessment = AssessmentCategory::Review;
        record.assessmentReasons.emplace_back(
            "The filename contains an executable-like extension followed by another extension.");
    }

    if (record.assessmentReasons.empty()) {
        record.assessmentReasons.emplace_back(
            "No configured heuristic raised a concern.");
    }
}

// Receives a file path and returns a broad configured type name derived from its extension.
std::string FileAnalyzer::detectType(const std::filesystem::path& path)
{
    const std::string extension = lowercase(path.extension().string());
    if (extension.empty()) {
        return "Unknown";
    }
    if (extension == ".exe" || extension == ".dll" || extension == ".msi") {
        return "Executable";
    }
    if (extension == ".jpg" || extension == ".jpeg" || extension == ".png" ||
        extension == ".gif" || extension == ".bmp") {
        return "Image";
    }
    if (extension == ".mp4" || extension == ".mkv" || extension == ".avi" ||
        extension == ".mov") {
        return "Video";
    }
    if (extension == ".zip" || extension == ".rar" || extension == ".7z" ||
        extension == ".tar" || extension == ".gz") {
        return "Archive";
    }
    if (extension == ".doc" || extension == ".docx" || extension == ".pdf" ||
        extension == ".txt") {
        return "Document";
    }
    return "Other";
}

} // namespace DiskGuard

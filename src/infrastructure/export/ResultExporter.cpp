#include "infrastructure/export/ResultExporter.h"

#include <chrono>
#include <cerrno>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace DiskGuard {

namespace {

// Receives text and returns it quoted with CSV double-quote escaping applied.
std::string csvEscape(const std::string& value)
{
    std::string escaped = "\"";
    for (const char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }
    escaped += '"';
    return escaped;
}

// Receives text and returns a JSON-escaped string without surrounding quotes.
std::string jsonEscape(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (const unsigned char character : value) {
        switch (character) {
        case '"':
            escaped += "\\\"";
            break;
        case '\\':
            escaped += "\\\\";
            break;
        case '\b':
            escaped += "\\b";
            break;
        case '\f':
            escaped += "\\f";
            break;
        case '\n':
            escaped += "\\n";
            break;
        case '\r':
            escaped += "\\r";
            break;
        case '\t':
            escaped += "\\t";
            break;
        default:
            if (character < 0x20) {
                constexpr char HEX[] = "0123456789abcdef";
                escaped += "\\u00";
                escaped += HEX[character >> 4];
                escaped += HEX[character & 0x0f];
            } else {
                escaped += static_cast<char>(character);
            }
        }
    }
    return escaped;
}

// Receives a filesystem path and returns a platform-appropriate string for export.
std::string pathToString(const std::filesystem::path& path)
{
#ifdef _WIN32
    const std::u8string utf8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
#else
    return path.string();
#endif
}

// Receives an open output stream and destination path, and throws when writing failed.
void checkStream(const std::ofstream& stream, const std::filesystem::path& destination)
{
    if (!stream) {
        throw std::system_error(errno,
                                std::generic_category(),
                                "Unable to write export file: " + destination.string());
    }
}

} // namespace

// Receives a destination path and records, then writes a CRLF CSV file and reports write failures.
void ResultExporter::writeCsv(const std::filesystem::path& destination,
                              const std::vector<FileRecord>& records) const
{
    std::ofstream output(destination, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::system_error(errno,
                                std::generic_category(),
                                "Unable to open export file: " + destination.string());
    }

    output << "Path,SizeBytes,Type,Modified,Assessment,Reasons\r\n";
    for (const auto& record : records) {
        const auto modified = record.modifiedTime.time_since_epoch().count() == 0
            ? std::string{}
            : std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
                  std::chrono::file_clock::to_sys(record.modifiedTime)
                      .time_since_epoch()).count());
        std::string reasons;
        for (std::size_t index = 0; index < record.assessmentReasons.size(); ++index) {
            if (index != 0) {
                reasons += "; ";
            }
            reasons += record.assessmentReasons[index];
        }

        output << csvEscape(pathToString(record.path)) << ','
               << record.sizeBytes << ','
               << csvEscape(record.fileType) << ','
               << csvEscape(modified) << ','
               << csvEscape(AssessmentCategoryName(record.assessment)) << ','
               << csvEscape(reasons) << "\r\n";
    }
    output.flush();
    checkStream(output, destination);
}

// Receives a destination path and records, then writes an escaped JSON array and reports write failures.
void ResultExporter::writeJson(const std::filesystem::path& destination,
                               const std::vector<FileRecord>& records) const
{
    std::ofstream output(destination, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::system_error(errno,
                                std::generic_category(),
                                "Unable to open export file: " + destination.string());
    }

    output << "[\n";
    for (std::size_t index = 0; index < records.size(); ++index) {
        const FileRecord& record = records[index];
        const auto modified = record.modifiedTime.time_since_epoch().count() == 0
            ? std::string{}
            : std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
                  std::chrono::file_clock::to_sys(record.modifiedTime)
                      .time_since_epoch()).count());

        output << "  {\n"
               << "    \"path\": \"" << jsonEscape(pathToString(record.path)) << "\",\n"
               << "    \"sizeBytes\": " << record.sizeBytes << ",\n"
               << "    \"type\": \"" << jsonEscape(record.fileType) << "\",\n"
               << "    \"modifiedUnixSeconds\": "
               << (modified.empty() ? "null" : modified) << ",\n"
               << "    \"assessment\": \""
               << AssessmentCategoryName(record.assessment) << "\",\n"
               << "    \"reasons\": [";
        for (std::size_t reasonIndex = 0;
             reasonIndex < record.assessmentReasons.size();
             ++reasonIndex) {
            output << (reasonIndex == 0 ? "" : ", ")
                   << "\"" << jsonEscape(record.assessmentReasons[reasonIndex]) << "\"";
        }
        output << "]\n  }" << (index + 1 == records.size() ? "\n" : ",\n");
    }
    output << "]\n";
    output.flush();
    checkStream(output, destination);
}

} // namespace DiskGuard

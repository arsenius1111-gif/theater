#ifndef THEATER_FILE_OPERATIONS_H
#define THEATER_FILE_OPERATIONS_H

#include <filesystem>
#include <functional>
#include <iosfwd>
#include <fstream>
#include <string>
#include <string_view>

namespace FileOperations {

using StreamWriter = std::function<void(std::ostream&)>;

[[nodiscard]] bool ensureParentDirectory(
    const std::filesystem::path& filePath,
    std::string& errorMessage
);

[[nodiscard]] bool ensureFileExists(
    const std::filesystem::path& filePath,
    std::string& errorMessage
);

[[nodiscard]] bool openInputFile(
    const std::filesystem::path& filePath,
    std::ifstream& input,
    std::string& errorMessage
);

[[nodiscard]] bool writeAtomically(
    const std::filesystem::path& filePath,
    const StreamWriter& writer,
    std::string& errorMessage
);

[[nodiscard]] bool quarantine(
    const std::filesystem::path& filePath,
    std::filesystem::path& quarantinedPath,
    std::string& errorMessage
);

} // namespace FileOperations

#endif

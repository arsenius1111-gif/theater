#ifndef THEATER_FILE_OPERATIONS_H
#define THEATER_FILE_OPERATIONS_H

#include <filesystem>
#include <fstream>
#include <iosfwd>
#include <string>
#include <string_view>

namespace FileOperations {

namespace detail {

using WriterCallback = void (*)(std::ostream&, void*);

[[nodiscard]] bool writeAtomicallyImpl(
    const std::filesystem::path& filePath,
    WriterCallback writer,
    void* writerContext,
    std::string& errorMessage
);

} // namespace detail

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

template <typename Writer>
[[nodiscard]] bool writeAtomically(
    const std::filesystem::path& filePath,
    Writer writer,
    std::string& errorMessage
) {
    const auto callback = [](std::ostream& output, void* context) {
        (*static_cast<Writer*>(context))(output);
    };

    return detail::writeAtomicallyImpl(
        filePath,
        callback,
        &writer,
        errorMessage
    );
}

[[nodiscard]] bool quarantine(
    const std::filesystem::path& filePath,
    std::filesystem::path& quarantinedPath,
    std::string& errorMessage
);

} // namespace FileOperations

#endif

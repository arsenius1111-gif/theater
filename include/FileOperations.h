#ifndef THEATER_FILE_OPERATIONS_H
#define THEATER_FILE_OPERATIONS_H

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace FileOperations {

namespace detail {

[[nodiscard]] bool createTemporaryPath(
    const std::filesystem::path& targetPath,
    std::filesystem::path& temporaryPath,
    std::string& errorMessage
);

[[nodiscard]] bool commitTemporaryFile(
    const std::filesystem::path& targetPath,
    const std::filesystem::path& temporaryPath,
    std::string& errorMessage
);

class TemporaryFileGuard {
public:
    explicit TemporaryFileGuard(std::filesystem::path path);
    TemporaryFileGuard(const TemporaryFileGuard&) = delete;
    TemporaryFileGuard& operator=(const TemporaryFileGuard&) = delete;
    TemporaryFileGuard(TemporaryFileGuard&&) = delete;
    TemporaryFileGuard& operator=(TemporaryFileGuard&&) = delete;
    ~TemporaryFileGuard();

    void release() noexcept;

private:
    std::filesystem::path path_;
    bool active_ = true;
};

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
    Writer&& writer,
    std::string& errorMessage
) {
    if (!ensureParentDirectory(filePath, errorMessage)) {
        return false;
    }

    std::filesystem::path temporaryPath;
    if (!detail::createTemporaryPath(filePath, temporaryPath, errorMessage)) {
        return false;
    }

    detail::TemporaryFileGuard temporaryGuard(temporaryPath);
    std::ofstream output(
        temporaryPath,
        std::ios::out | std::ios::trunc | std::ios::binary
    );

    if (!output.is_open()) {
        errorMessage = "Не удалось создать временный файл для " + filePath.string() + ".";
        return false;
    }

    // Если writer выбросит исключение, деструкторы сначала закроют поток,
    // а затем удалят временный файл через TemporaryFileGuard.
    std::forward<Writer>(writer)(output);
    output.flush();

    if (!output.good()) {
        errorMessage = "Ошибка записи временного файла для " + filePath.string() + ".";
        return false;
    }

    output.close();
    if (output.fail()) {
        errorMessage = "Не удалось завершить запись временного файла для " + filePath.string() + ".";
        return false;
    }

    if (!detail::commitTemporaryFile(filePath, temporaryPath, errorMessage)) {
        return false;
    }

    temporaryGuard.release();
    return true;
}

[[nodiscard]] bool quarantine(
    const std::filesystem::path& filePath,
    std::filesystem::path& quarantinedPath,
    std::string& errorMessage
);

} // namespace FileOperations

#endif

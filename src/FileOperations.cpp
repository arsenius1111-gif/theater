#include "../include/FileOperations.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <system_error>
#include <utility>

namespace FileOperations {

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t maxInputFileSize = 64ULL * 1024ULL * 1024ULL;
constexpr std::size_t maxUniquePathAttempts = 1'000'000;

std::string timeSuffix() {
    const auto now = std::chrono::system_clock::now();
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ).count();

    return std::format("{}", milliseconds);
}

[[nodiscard]] bool uniqueSiblingPath(
    const fs::path& original,
    std::string_view suffix,
    fs::path& candidate,
    std::string& errorMessage
) {
    const std::string base = original.string() + std::string(suffix) + "_" + timeSuffix();
    candidate = fs::path(base);

    for (std::size_t index = 0; index < maxUniquePathAttempts; ++index) {
        std::error_code error;
        const bool candidateExists = fs::exists(candidate, error);

        if (error) {
            errorMessage = std::format(
                "Не удалось проверить доступность имени файла {}: {}",
                candidate.string(),
                error.message()
            );
            return false;
        }

        if (!candidateExists) {
            return true;
        }

        candidate = fs::path(std::format("{}.{}", base, index + 1));
    }

    errorMessage = std::format(
        "Не удалось подобрать свободное имя рядом с файлом {}.",
        original.string()
    );
    return false;
}

class TemporaryFileGuard {
public:
    explicit TemporaryFileGuard(fs::path path)
        : path_(std::move(path)) {}

    TemporaryFileGuard(const TemporaryFileGuard&) = delete;
    TemporaryFileGuard& operator=(const TemporaryFileGuard&) = delete;

    ~TemporaryFileGuard() {
        if (active_) {
            std::error_code ignored;
            fs::remove(path_, ignored);
        }
    }

    void release() noexcept {
        active_ = false;
    }

private:
    fs::path path_;
    bool active_ = true;
};

} // namespace

bool ensureParentDirectory(const fs::path& filePath, std::string& errorMessage) {
    const fs::path parent = filePath.parent_path();
    if (parent.empty()) {
        return true;
    }

    std::error_code error;
    fs::create_directories(parent, error);

    if (error) {
        errorMessage = std::format(
            "Не удалось создать папку {}: {}",
            parent.string(),
            error.message()
        );
        return false;
    }

    return true;
}

bool ensureFileExists(const fs::path& filePath, std::string& errorMessage) {
    if (!ensureParentDirectory(filePath, errorMessage)) {
        return false;
    }

    std::error_code error;
    const bool exists = fs::exists(filePath, error);
    if (error) {
        errorMessage = std::format(
            "Не удалось проверить файл {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    if (exists) {
        if (const bool regularFile = fs::is_regular_file(filePath, error);
            error || !regularFile) {
            errorMessage = std::format(
                "Путь {} не является обычным файлом.",
                filePath.string()
            );
            return false;
        }
        return true;
    }

    std::ofstream output(filePath, std::ios::out | std::ios::app | std::ios::binary);
    if (!output.is_open() || !output.good()) {
        errorMessage = std::format(
            "Не удалось создать файл {}.",
            filePath.string()
        );
        return false;
    }

    output.close();
    if (output.fail()) {
        errorMessage = std::format(
            "Не удалось завершить создание файла {}.",
            filePath.string()
        );
        return false;
    }

    return true;
}

bool openInputFile(
    const fs::path& filePath,
    std::ifstream& input,
    std::string& errorMessage
) {
    std::error_code error;
    const bool exists = fs::exists(filePath, error);

    if (error) {
        errorMessage = std::format(
            "Не удалось проверить файл {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    if (!exists) {
        errorMessage = std::format("Файл не найден: {}.", filePath.string());
        return false;
    }

    if (const bool regularFile = fs::is_regular_file(filePath, error);
        error || !regularFile) {
        errorMessage = std::format(
            "Путь {} не является доступным обычным файлом.",
            filePath.string()
        );
        return false;
    }

    const auto size = fs::file_size(filePath, error);
    if (error) {
        errorMessage = std::format(
            "Не удалось определить размер файла {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    if (size > maxInputFileSize) {
        errorMessage = std::format(
            "Файл {} превышает допустимый размер 64 МБ.",
            filePath.string()
        );
        return false;
    }

    input.close();
    input.clear();
    input.open(filePath, std::ios::in | std::ios::binary);

    if (!input.is_open() || !input.good()) {
        errorMessage = std::format(
            "Не удалось открыть файл для чтения: {}.",
            filePath.string()
        );
        return false;
    }

    return true;
}

namespace detail {

bool writeAtomicallyImpl(
    const fs::path& filePath,
    WriterCallback writer,
    void* writerContext,
    std::string& errorMessage
) {
    if (!ensureParentDirectory(filePath, errorMessage)) {
        return false;
    }

    fs::path temporary;
    if (!uniqueSiblingPath(filePath, ".tmp", temporary, errorMessage)) {
        return false;
    }

    TemporaryFileGuard temporaryGuard(temporary);
    std::ofstream output(temporary, std::ios::out | std::ios::trunc | std::ios::binary);

    if (!output.is_open()) {
        errorMessage = std::format(
            "Не удалось создать временный файл для {}.",
            filePath.string()
        );
        return false;
    }

    writer(output, writerContext);
    output.flush();

    if (!output.good()) {
        errorMessage = std::format(
            "Ошибка записи временного файла для {}.",
            filePath.string()
        );
        return false;
    }

    output.close();
    if (output.fail()) {
        errorMessage = std::format(
            "Не удалось завершить запись временного файла для {}.",
            filePath.string()
        );
        return false;
    }

    std::error_code error;
    const bool targetExists = fs::exists(filePath, error);
    if (error) {
        errorMessage = std::format(
            "Не удалось проверить целевой файл {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    fs::path backup;
    if (targetExists) {
        if (const bool regularTarget = fs::is_regular_file(filePath, error);
            error || !regularTarget) {
            errorMessage = std::format(
                "Целевой путь {} не является обычным файлом.",
                filePath.string()
            );
            return false;
        }

        if (!uniqueSiblingPath(filePath, ".backup", backup, errorMessage)) {
            return false;
        }

        fs::rename(filePath, backup, error);
        if (error) {
            errorMessage = std::format(
                "Не удалось подготовить замену файла {}: {}",
                filePath.string(),
                error.message()
            );
            return false;
        }
    }

    fs::rename(temporary, filePath, error);
    if (error) {
        const std::string replaceError = error.message();

        if (targetExists) {
            std::error_code restoreError;
            fs::rename(backup, filePath, restoreError);
            if (restoreError) {
                errorMessage = std::format(
                    "Не удалось заменить {} ({}); резервная копия осталась в {}.",
                    filePath.string(),
                    replaceError,
                    backup.string()
                );
                return false;
            }
        }

        errorMessage = std::format(
            "Не удалось завершить сохранение {}: {}",
            filePath.string(),
            replaceError
        );
        return false;
    }

    temporaryGuard.release();

    if (targetExists) {
        std::error_code removeError;
        fs::remove(backup, removeError);
        // Невозможность удалить временную резервную копию не отменяет
        // успешно выполненное сохранение; оставляем её для ручной очистки.
    }

    return true;
}

} // namespace detail

bool quarantine(
    const fs::path& filePath,
    fs::path& quarantinedPath,
    std::string& errorMessage
) {
    std::error_code error;
    if (const bool exists = fs::exists(filePath, error); error || !exists) {
        errorMessage = error
            ? std::format("Не удалось проверить повреждённый файл {}: {}", filePath.string(), error.message())
            : std::format("Повреждённый файл {} больше не существует.", filePath.string());
        return false;
    }

    if (const bool regularFile = fs::is_regular_file(filePath, error);
        error || !regularFile) {
        errorMessage = std::format(
            "Повреждённый путь {} не является обычным файлом.",
            filePath.string()
        );
        return false;
    }

    if (!uniqueSiblingPath(filePath, ".broken", quarantinedPath, errorMessage)) {
        return false;
    }

    fs::rename(filePath, quarantinedPath, error);
    if (error) {
        errorMessage = std::format(
            "Не удалось изолировать повреждённый файл {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    return true;
}

} // namespace FileOperations

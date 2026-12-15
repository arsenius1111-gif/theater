#include "../include/FileOperations.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <utility>

namespace FileOperations {

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t maxInputFileSize = 64ULL * 1024ULL * 1024ULL;

std::string timeSuffix() {
    const auto now = std::chrono::system_clock::now();
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ).count();

    return std::format("{}", milliseconds);
}

fs::path uniqueSiblingPath(const fs::path& original, std::string_view suffix) {
    const std::string base = original.string() + std::string(suffix) + "_" + timeSuffix();
    fs::path candidate(base);
    std::error_code error;

    for (std::size_t index = 1; fs::exists(candidate, error) && !error; ++index) {
        candidate = fs::path(std::format("{}.{}", base, index));
    }

    return candidate;
}

void removeTemporaryFile(const fs::path& path) noexcept {
    std::error_code ignored;
    fs::remove(path, ignored);
}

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
        if (!fs::is_regular_file(filePath, error) || error) {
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

    const bool regularFile = fs::is_regular_file(filePath, error);
    if (error || !regularFile) {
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

bool writeAtomically(
    const fs::path& filePath,
    const StreamWriter& writer,
    std::string& errorMessage
) {
    if (!ensureParentDirectory(filePath, errorMessage)) {
        return false;
    }

    const fs::path temporary = uniqueSiblingPath(filePath, ".tmp");
    std::ofstream output(temporary, std::ios::out | std::ios::trunc | std::ios::binary);

    if (!output.is_open()) {
        errorMessage = std::format(
            "Не удалось создать временный файл для {}.",
            filePath.string()
        );
        return false;
    }

    try {
        writer(output);
        output.flush();

        if (!output.good()) {
            output.close();
            removeTemporaryFile(temporary);
            errorMessage = std::format(
                "Ошибка записи временного файла для {}.",
                filePath.string()
            );
            return false;
        }

        output.close();
        if (output.fail()) {
            removeTemporaryFile(temporary);
            errorMessage = std::format(
                "Не удалось завершить запись временного файла для {}.",
                filePath.string()
            );
            return false;
        }
    } catch (...) {
        output.close();
        removeTemporaryFile(temporary);
        throw;
    }

    std::error_code error;
    const bool targetExists = fs::exists(filePath, error);
    if (error) {
        removeTemporaryFile(temporary);
        errorMessage = std::format(
            "Не удалось проверить целевой файл {}: {}",
            filePath.string(),
            error.message()
        );
        return false;
    }

    fs::path backup;
    if (targetExists) {
        const bool regularTarget = fs::is_regular_file(filePath, error);
        if (error || !regularTarget) {
            removeTemporaryFile(temporary);
            errorMessage = std::format(
                "Целевой путь {} не является обычным файлом.",
                filePath.string()
            );
            return false;
        }

        backup = uniqueSiblingPath(filePath, ".backup");
        fs::rename(filePath, backup, error);
        if (error) {
            removeTemporaryFile(temporary);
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
        removeTemporaryFile(temporary);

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

    if (targetExists) {
        std::error_code removeError;
        fs::remove(backup, removeError);
        // Невозможность удалить временную резервную копию не отменяет
        // успешно выполненное сохранение; оставляем её для ручной очистки.
    }

    return true;
}

bool quarantine(
    const fs::path& filePath,
    fs::path& quarantinedPath,
    std::string& errorMessage
) {
    std::error_code error;
    const bool exists = fs::exists(filePath, error);

    if (error || !exists) {
        errorMessage = error
            ? std::format("Не удалось проверить повреждённый файл {}: {}", filePath.string(), error.message())
            : std::format("Повреждённый файл {} больше не существует.", filePath.string());
        return false;
    }

    const bool regularFile = fs::is_regular_file(filePath, error);
    if (error || !regularFile) {
        errorMessage = std::format(
            "Повреждённый путь {} не является обычным файлом.",
            filePath.string()
        );
        return false;
    }

    quarantinedPath = uniqueSiblingPath(filePath, ".broken");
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

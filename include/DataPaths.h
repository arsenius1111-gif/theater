#ifndef THEATER_DATA_PATHS_H
#define THEATER_DATA_PATHS_H

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace DataPaths {

namespace detail {

// Ищет корень проекта вверх от текущей рабочей папки.
// Корень определяется по main.cpp и include/Storage.h.
inline std::filesystem::path findProjectRoot() {
    std::error_code error;
    std::filesystem::path current = std::filesystem::current_path(error);

    if (error) {
        return std::filesystem::path(".");
    }

    const std::filesystem::path originalDirectory = current;

    for (std::size_t depth = 0; depth < 16; ++depth) {
        error.clear();
        const bool hasMain = std::filesystem::is_regular_file(
            current / "main.cpp", error
        );

        error.clear();
        const bool hasStorageHeader = std::filesystem::is_regular_file(
            current / "include" / "Storage.h", error
        );

        if (hasMain && hasStorageHeader) {
            return current;
        }

        const std::filesystem::path parent = current.parent_path();
        if (parent.empty() || parent == current) {
            break;
        }

        current = parent;
    }

    // Резервный вариант для запуска из отдельно скопированной папки data.
    if (originalDirectory.filename() == "data") {
        return originalDirectory.parent_path();
    }

    return originalDirectory;
}

inline std::filesystem::path resolveDataDirectory() {
    return findProjectRoot() / "data";
}

inline const std::filesystem::path dataDirectory = resolveDataDirectory();

} // namespace detail

// Пути абсолютные: результат не зависит от того, запущена ли программа
// из корня проекта или из вложенной папки.
inline const std::string directory = detail::dataDirectory.string();
inline const std::string state = (detail::dataDirectory / "state.txt").string();
inline const std::string importFile = (detail::dataDirectory / "import.txt").string();
inline const std::string exportFile = (detail::dataDirectory / "export.txt").string();
inline const std::string report = (detail::dataDirectory / "report.txt").string();
inline const std::string journal = (detail::dataDirectory / "theater.log").string();

} // namespace DataPaths

#endif

#ifndef THEATER_DATA_PATHS_H
#define THEATER_DATA_PATHS_H

#include <filesystem>
#include <string>

namespace DataPaths {

namespace fs = std::filesystem;

inline fs::path detectProjectRoot() {
    std::error_code error;
    fs::path candidate = fs::current_path(error);

    if (error) {
        return fs::path(".");
    }

    // Поднимаемся вверх, пока не найдём маркеры корня проекта.
    // Это позволяет запускать программу из корня, data или data/data.
    while (!candidate.empty()) {
        error.clear();
        const bool hasMain = fs::is_regular_file(candidate / "main.cpp", error);
        if (error) {
            error.clear();
        }

        const bool hasStorageHeader =
            fs::is_regular_file(candidate / "include" / "Storage.h", error);
        if (error) {
            error.clear();
        }

        if (hasMain && hasStorageHeader) {
            return candidate;
        }

        const fs::path parent = candidate.parent_path();
        if (parent == candidate || parent.empty()) {
            break;
        }
        candidate = parent;
    }

    // Резервный вариант для запуска вне дерева проекта:
    // пути остаются относительными к текущему каталогу.
    return fs::current_path(error);
}

inline const fs::path projectRoot = detectProjectRoot();
inline const std::string directory = (projectRoot / "data").string();
inline const std::string state = (projectRoot / "data" / "state.txt").string();
inline const std::string importFile = (projectRoot / "data" / "import.txt").string();
inline const std::string exportFile = (projectRoot / "data" / "export.txt").string();
inline const std::string report = (projectRoot / "data" / "report.txt").string();
inline const std::string journal = (projectRoot / "data" / "theater.log").string();

} // namespace DataPaths

#endif

#ifndef THEATER_STORAGE_H
#define THEATER_STORAGE_H

#include "Collection.h"
#include "DataPaths.h"
#include "Hall.h"
#include "Performance.h"

#include <filesystem>
#include <memory>

class Storage {
public:
    using Catalog = Collection<std::shared_ptr<Performance>>;

    // Подготавливает папку данных и служебные файлы.
    static bool ensureDataFiles();

    // Сохраняет внутреннее состояние приложения.
    static bool save(
        const Collection<Hall>& halls,
        const Catalog& catalog,
        const std::filesystem::path& path = DataPaths::state
    );

    // Загружает внутреннее состояние. Некорректный файл изолируется.
    static bool load(
        Collection<Hall>& halls,
        Catalog& catalog,
        const std::filesystem::path& path = DataPaths::state
    );

    // Создаёт отдельный файл для передачи/резервного экспорта.
    static bool exportState(
        const Collection<Hall>& halls,
        const Catalog& catalog,
        const std::filesystem::path& path = DataPaths::exportFile
    );

    // Проверяет внешний файл и только затем заменяет состояние в памяти.
    static bool importState(
        Collection<Hall>& halls,
        Catalog& catalog,
        const std::filesystem::path& path = DataPaths::importFile
    );

    // Формирует отчёт по данным, находящимся в памяти в момент вызова.
    static bool createReport(
        const Collection<Hall>& halls,
        const Catalog& catalog,
        const std::filesystem::path& path = DataPaths::report
    );

    // Совместимый публичный метод изоляции повреждённого файла.
    static bool quarantine(
        const std::filesystem::path& path = DataPaths::state
    );
};

#endif

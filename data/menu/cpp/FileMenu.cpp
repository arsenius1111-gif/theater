#include "FileMenu.h"

#include "../../include/DataPaths.h"
#include "../../include/InputReader.h"
#include "../../include/Logger.h"
#include "../../include/Storage.h"

#include <filesystem>
#include <format>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;

using Catalog = Collection<std::shared_ptr<Performance>>;

constexpr std::size_t journalLinesToShow = 50;

void showFileMenu() {
    std::cout << "\n========== РАБОТА С ФАЙЛАМИ ==========\n";
    std::cout << "1. Сохранить текущее состояние\n";
    std::cout << "2. Загрузить сохранённое состояние\n";
    std::cout << "3. Экспортировать состояние в export.txt\n";
    std::cout << "4. Импортировать состояние из import.txt\n";
    std::cout << "5. Сформировать отчёт о текущем состоянии\n";
    std::cout << "6. Просмотреть журнал действий\n";
    std::cout << "7. Показать расположение файлов\n";
    std::cout << "8. Вернуться в главное меню\n";
    std::cout << "Выберите действие: ";
}

void saveState(const Collection<Hall>& halls, const Catalog& catalog) {
    Logger::info("Запрошено сохранение состояния.");

    if (Storage::save(halls, catalog)) {
        std::cout << "Состояние сохранено: " << DataPaths::state << '\n';
    } else {
        std::cout << "Не удалось сохранить состояние. Проверьте журнал.\n";
    }
}

void loadState(Collection<Hall>& halls, Catalog& catalog) {
    Logger::info("Запрошена загрузка сохранённого состояния.");

    if (Storage::load(halls, catalog)) {
        std::cout << "Состояние загружено: " << DataPaths::state << '\n';
    } else {
        std::cout << "Загрузка отклонена. Текущие данные не изменены; подробности в журнале.\n";
    }
}

void exportState(const Collection<Hall>& halls, const Catalog& catalog) {
    Logger::info("Запрошен экспорт состояния.");

    if (Storage::exportState(halls, catalog)) {
        std::cout << "Файл экспорта создан: " << DataPaths::exportFile << '\n';
    } else {
        std::cout << "Не удалось выполнить экспорт. Проверьте журнал.\n";
    }
}

void importState(Collection<Hall>& halls, Catalog& catalog) {
    Logger::info("Запрошен импорт состояния.");

    if (Storage::importState(halls, catalog)) {
        std::cout << "Данные импортированы из: " << DataPaths::importFile << '\n';
    } else {
        std::cout << "Импорт отклонён. Текущие данные не изменены; проверьте журнал.\n";
    }
}

void createReport(const Collection<Hall>& halls, const Catalog& catalog) {
    Logger::info("Запрошено формирование отчёта по текущему состоянию.");

    if (Storage::createReport(halls, catalog)) {
        std::cout << "Отчёт сформирован: " << DataPaths::report << '\n';
    } else {
        std::cout << "Не удалось сформировать отчёт. Проверьте журнал.\n";
    }
}

void showJournal() {
    std::vector<std::string> lines;
    Logger::info("Открыт просмотр журнала.");

    if (!Logger::readLastLines(lines, journalLinesToShow)) {
        std::cout << "Не удалось прочитать журнал: " << Logger::path() << '\n';
        Logger::error("Не удалось прочитать журнал.");
        return;
    }

    std::cout << std::format(
        "\n===== ЖУРНАЛ ДЕЙСТВИЙ (последние записи: {}) =====\n",
        lines.size()
    );

    for (const std::string& line : lines) {
        std::cout << line << '\n';
    }
}

void printFileInfo(const std::string& title, const fs::path& path) {
    std::error_code error;
    const fs::path absolute = fs::absolute(path, error);

    std::cout << title << ": "
              << (error ? path.string() : absolute.string());

    error.clear();
    const bool exists = fs::exists(path, error);
    if (error) {
        std::cout << " (ошибка проверки)\n";
        Logger::error(std::format("Не удалось проверить путь {}.", path.string()));
        return;
    }

    if (!exists) {
        std::cout << " (ещё не создан)\n";
        return;
    }

    const bool directory = fs::is_directory(path, error);
    if (error) {
        std::cout << " (ошибка определения типа)\n";
        Logger::error(std::format("Не удалось определить тип пути {}.", path.string()));
        return;
    }

    if (directory) {
        std::cout << " (каталог)\n";
        return;
    }

    if (const bool regularFile = fs::is_regular_file(path, error);
        error || !regularFile) {
        std::cout << " (не обычный файл)\n";
        Logger::error(std::format("Путь {} не является обычным файлом.", path.string()));
        return;
    }

    const auto size = fs::file_size(path, error);
    if (error) {
        std::cout << " (размер неизвестен)\n";
        Logger::error(std::format("Не удалось получить размер файла {}.", path.string()));
    } else {
        std::cout << std::format(" ({} байт)\n", size);
    }
}

void showLocations() {
    Logger::info("Открыто расположение файлов.");

    std::cout << "\nРасположение файлов:\n";
    printFileInfo("Папка данных       ", DataPaths::directory);
    printFileInfo("Внутреннее состояние", DataPaths::state);
    printFileInfo("Файл импорта       ", DataPaths::importFile);
    printFileInfo("Файл экспорта      ", DataPaths::exportFile);
    printFileInfo("Текстовый отчёт    ", DataPaths::report);
    printFileInfo("Журнал действий    ", DataPaths::journal);
}

} // namespace

void FileMenu::run(Collection<Hall>& halls, Catalog& catalog) {
    Logger::info("Открыто меню работы с файлами.");
    bool running = true;

    while (running) {
        showFileMenu();
        int choice = -1;

        if (!InputReader::readInteger(choice, "меню работы с файлами")) {
            continue;
        }

        switch (choice) {
        case 1:
            saveState(halls, catalog);
            break;
        case 2:
            loadState(halls, catalog);
            break;
        case 3:
            exportState(halls, catalog);
            break;
        case 4:
            importState(halls, catalog);
            break;
        case 5:
            createReport(halls, catalog);
            break;
        case 6:
            showJournal();
            break;
        case 7:
            showLocations();
            break;
        case 8:
            running = false;
            break;
        default:
            std::cout << "Такого пункта меню нет.\n";
            Logger::warning(
                std::format("Выбран несуществующий пункт меню файлов: {}.", choice)
            );
        }
    }

    Logger::info("Выполнен выход из меню работы с файлами.");
}

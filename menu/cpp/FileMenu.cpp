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
    std::cout << "1. Сохранить состояние системы\n";
    std::cout << "2. Загрузить состояние системы\n";
    std::cout << "3. Сформировать текстовый отчёт\n";
    std::cout << "4. Просмотреть журнал действий\n";
    std::cout << "5. Показать расположение файлов\n";
    std::cout << "6. Вернуться в главное меню\n";
    std::cout << "Выберите действие: ";
}

void saveState(
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    Logger::info("Пользователь запросил сохранение состояния.");

    if (Storage::save(halls, catalog)) {
        std::cout << "Состояние успешно сохранено: "
                  << DataPaths::state << '\n';
    } else {
        std::cout << "Не удалось сохранить состояние. "
                     "Подробности — в журнале.\n";
    }
}

void loadState(
    Collection<Hall>& halls,
    Catalog& catalog
) {
    Logger::info("Пользователь запросил загрузку состояния.");

    std::error_code pathError;
    const fs::path absolutePath = fs::absolute(
        DataPaths::state,
        pathError
    );

    std::cout << "Файл загрузки: "
              << (pathError ? DataPaths::state : absolutePath.string())
              << '\n';

    if (Storage::load(halls, catalog)) {
        std::cout << "Состояние успешно загружено: "
                  << DataPaths::state << '\n';
        return;
    }

    std::vector<std::string> errorLines;

    if (Logger::readLastLines(errorLines, 1) && !errorLines.empty()) {
        std::cout << "Причина отказа: " << errorLines.back() << '\n';
    }

    std::cout << "Не удалось загрузить состояние. "
                 "Текущие данные не изменены.\n";
}

void createReport(
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    Logger::info("Пользователь запросил формирование отчёта.");

    if (Storage::createReport(halls, catalog)) {
        std::cout << "Отчёт сформирован: "
                  << DataPaths::report << '\n';
    } else {
        std::cout << "Не удалось сформировать отчёт. "
                     "Подробности — в журнале.\n";
    }
}

void showJournal() {
    std::vector<std::string> lines;

    Logger::info("Пользователь открыл просмотр журнала.");

    if (!Logger::readLastLines(lines, journalLinesToShow)) {
        std::cout << "Не удалось открыть журнал: "
                  << Logger::path() << '\n';
        Logger::error("Не удалось прочитать журнал для просмотра.");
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

void printFileInfo(
    const std::string& title,
    const fs::path& path
) {
    std::error_code error;
    const fs::path absolute = fs::absolute(path, error);

    std::cout << title << ": "
              << (error ? path.string() : absolute.string());

    if (!fs::exists(path, error)) {
        std::cout << " (ещё не создан)\n";
    } else if (fs::is_regular_file(path, error)) {
        const auto size = fs::file_size(path, error);

        if (error) {
            std::cout << " (размер неизвестен)\n";
        } else {
            std::cout << std::format(" ({} байт)\n", size);
        }
    } else {
        std::cout << '\n';
    }
}

void showLocations() {
    Logger::info("Пользователь открыл расположение файлов.");

    std::cout << "\nРасположение файлов:\n";

    printFileInfo("Папка данных      ", DataPaths::directory);
    printFileInfo("Состояние системы ", DataPaths::state);
    printFileInfo("Текстовый отчёт   ", DataPaths::report);
    printFileInfo("Журнал действий   ", DataPaths::journal);
}

}

void FileMenu::run(
    Collection<Hall>& halls,
    Catalog& catalog
) {
    Logger::info("Пользователь открыл меню работы с файлами.");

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
            createReport(halls, catalog);
            break;

        case 4:
            showJournal();
            break;

        case 5:
            showLocations();
            break;

        case 6:
            running = false;
            break;

        default:
            std::cout << "Такого пункта меню нет.\n";

            Logger::warning(
                std::format(
                    "Выбран несуществующий пункт меню файлов: {}.",
                    choice
                )
            );
        }
    }

    Logger::info("Пользователь вышел из меню работы с файлами.");
}
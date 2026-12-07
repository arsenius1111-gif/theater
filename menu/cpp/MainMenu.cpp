#include "MainMenu.h"
#include "HallMenu.h"
#include "PerformanceMenu.h"
#include "FileMenu.h"
#include "Ballet.h"
#include "Musical.h"
#include "Opera.h"
#include "../../include/DataPaths.h"
#include "../../include/InputReader.h"
#include "../../include/Logger.h"
#include "../../include/Storage.h"

#include "../../Exceptions/InputClosedException.h"
#include "../../Exceptions/InvalidDataException.h"
#include "../../Exceptions/DuplicateHallException.h"
#include "../../Exceptions/CapacityExceededException.h"
#include "../../Exceptions/NotFoundException.h"
#include "../../Exceptions/OutOfRangeException.h"
#include "../../Exceptions/InvalidOperationException.h"

#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <system_error>

MainMenu::MainMenu() {
    std::error_code error;

    Logger::info(
        "Программа запущена. Рабочая папка: "
        + std::filesystem::current_path(error).string());

    Storage::ensureDataFiles();

    if (!std::filesystem::exists(DataPaths::state)) {
        initDatabase();
        Storage::save(halls, catalog);
        Logger::info("Файл состояния не найден, создана начальная база данных.");
        return;
    }

    if (Storage::load(halls, catalog)) {
        return;
    }

    std::cout << "Не удалось загрузить сохранённое состояние. "
                 "Будет создана начальная база данных.\n";

    Logger::warning("Загрузка состояния при запуске не удалась.");

    Storage::quarantine();
    initDatabase();
    Storage::save(halls, catalog);

    Logger::warning("Создана начальная база данных вместо повреждённой.");
}

void MainMenu::clearInput() const {
    std::cin.clear();
    std::cin.ignore(
        (std::numeric_limits<std::streamsize>::max)(), '\n');
}

void MainMenu::initDatabase() {
    halls.clear();
    catalog.clear();

    halls.emplace(1, 100);
    halls.emplace(2, 50);

    catalog.add(std::make_shared<Opera>(
        "Гамлет", "Уильям Шекспир", 150, 16, true));

    catalog.add(std::make_shared<Ballet>(
        "Щелкунчик", "Пётр Чайковский", 120, 6, 24));

    catalog.add(std::make_shared<Musical>(
        "Ревизор", "Николай Гоголь", 140, 12, false));

    catalog.add(std::make_shared<Opera>(
        "Мастер и Маргарита", "Михаил Булгаков", 180, 16, false));

    halls[0] += catalog[0];
    halls[0] += catalog[1];
}

namespace {

using Catalog = Collection<std::shared_ptr<Performance>>;

void showMainMenu() {
    std::cout << "\n========== ТЕАТР ==========\n";
    std::cout << "1. Просмотреть каталог спектаклей\n";
    std::cout << "2. Управление залами\n";
    std::cout << "3. Сравнить спектакли\n";
    std::cout << "4. Добавить спектакль в каталог\n";
    std::cout << "5. Создать зал\n";
    std::cout << "6. Демонстрация полиморфизма\n";
    std::cout << "7. Работа с коллекцией спектаклей\n";
    std::cout << "8. Работа с файлами\n";
    std::cout << "0. Выход\n";
    std::cout << "Выберите действие: ";
}

// Завершение работы: автосохранение и запись в журнал.
void finishWork(const Collection<Hall>& halls, const Catalog& catalog) {
    if (!Storage::save(halls, catalog)) {
        std::cout << "Не удалось сохранить состояние при выходе. "
                     "Подробности — в журнале.\n";
    }

    Logger::info("Программа завершена.");
    std::cout << "Программа завершена.\n";
}

void processMainMenuChoice(
    int choice,
    Collection<Hall>& halls,
    Catalog& catalog,
    bool& running
) {
    switch (choice) {
    case 1:
        Logger::info("Пользователь открыл каталог спектаклей.");
        PerformanceMenu::showAll(catalog);
        break;

    case 2:
        Logger::info("Пользователь открыл управление залами.");
        HallMenu::manage(halls, catalog);
        Storage::save(halls, catalog);
        break;

    case 3:
        Logger::info("Пользователь запустил сравнение спектаклей.");
        PerformanceMenu::compare(catalog);
        break;

    case 4:
        Logger::info("Пользователь выбрал добавление спектакля.");
        PerformanceMenu::create(catalog);
        Storage::save(halls, catalog);
        break;

    case 5:
        Logger::info("Пользователь выбрал создание зала.");
        HallMenu::create(halls);
        Storage::save(halls, catalog);
        break;

    case 6:
        Logger::info("Пользователь открыл демонстрацию полиморфизма.");
        PerformanceMenu::showInheritanceDemo();
        break;

    case 7:
        Logger::info("Пользователь открыл управление коллекцией спектаклей.");
        PerformanceMenu::manageCollection(catalog, halls);
        Storage::save(halls, catalog);
        break;

    case 8:
        FileMenu::run(halls, catalog);
        break;

    case 0:
        Logger::info("Пользователь выбрал выход из программы.");
        finishWork(halls, catalog);
        running = false;
        break;

    default:
        std::cout << "Такого пункта меню нет.\n";
        Logger::warning(
            "Выбран несуществующий пункт главного меню: "
            + std::to_string(choice) + ".");
    }
}

}

void MainMenu::run() {
    bool running = true;

    while (running) {
        try {
            showMainMenu();

            int choice = -1;

            if (!InputReader::readInteger(choice, "главное меню")) {
                continue;
            }

            processMainMenuChoice(choice, halls, catalog, running);
        }
        catch (const InputClosedException&) {
            std::cout << "\nПоток ввода закрыт. Завершение работы.\n";
            Logger::warning("Ввод закрыт, выполняется завершение работы.");
            finishWork(halls, catalog);
            running = false;
        }
        catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const DuplicateHallException& e) {
            std::cout << "Ошибка создания зала: " << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const CapacityExceededException& e) {
            std::cout << "Превышена вместимость зала: "
                      << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const NotFoundException& e) {
            std::cout << "Элемент не найден: " << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const OutOfRangeException& e) {
            std::cout << "Выход за границы коллекции: "
                      << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const InvalidOperationException& e) {
            std::cout << "Недопустимая операция: " << e.what() << '\n';
            Logger::exception("Главное меню", e);
        }
        catch (const std::exception& e) {
            std::cout << "Непредвиденная ошибка: " << e.what() << '\n';
            Logger::exception("Непредвиденная ошибка в главном меню", e);
        }
    }
}
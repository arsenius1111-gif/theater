
#include "MainMenu.h"
#include "HallMenu.h"
#include "PerformanceMenu.h"
#include "Ballet.h"
#include "Musical.h"
#include "Opera.h"
#include "../../include/Storage.h"

#include "../../Exceptions/InvalidDataException.h"
#include "../../Exceptions/DuplicateHallException.h"
#include "../../Exceptions/CapacityExceededException.h"
#include "../../Exceptions/NotFoundException.h"
#include "../../Exceptions/OutOfRangeException.h"
#include "../../Exceptions/InvalidOperationException.h"

#include <filesystem>
#include <charconv>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

MainMenu::MainMenu() {
    if (std::filesystem::exists("data/state.txt")) {
        if (!Storage::load(halls, catalog)) {
            std::cout << "Не удалось загрузить сохранённое состояние. "
                         "Будет создана начальная база данных.\n";

            Storage::log(
                "ВНИМАНИЕ: загрузка не удалась; создана начальная база данных.");

            initDatabase();
        }
    } else {
        initDatabase();
        Storage::save(halls, catalog);
        Storage::log("Создана начальная база данных театра.");
    }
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

void processMainMenuChoice(
    int choice,
    Collection<Hall>& halls,
    Collection<std::shared_ptr<Performance>>& catalog,
    bool& running
) {
    switch (choice) {
    case 1:
        Storage::log("Пользователь открыл каталог спектаклей.");
        PerformanceMenu::showAll(catalog);
        break;

    case 2:
        Storage::log("Пользователь открыл управление залами.");
        HallMenu::manage(halls, catalog);
        Storage::save(halls, catalog);
        break;

    case 3:
        Storage::log("Пользователь запустил сравнение спектаклей.");
        PerformanceMenu::compare(catalog);
        break;

    case 4:
        Storage::log("Пользователь выбрал добавление спектакля.");
        PerformanceMenu::create(catalog);
        Storage::save(halls, catalog);
        break;

    case 5:
        Storage::log("Пользователь выбрал создание зала.");
        HallMenu::create(halls);
        Storage::save(halls, catalog);
        break;

    case 6:
        Storage::log("Пользователь открыл демонстрацию полиморфизма.");
        PerformanceMenu::showInheritanceDemo();
        break;

    case 7:
        Storage::log("Пользователь открыл управление коллекцией спектаклей.");
        PerformanceMenu::manageCollection(catalog, halls);
        Storage::save(halls, catalog);
        break;

    case 8:
        if (Storage::save(halls, catalog)) {
            std::cout << "Состояние успешно сохранено.\n";
        } else {
            std::cout << "Не удалось сохранить состояние. Подробности — в журнале.\n";
        }
        break;

    case 9:
        if (Storage::load(halls, catalog)) {
            std::cout << "Состояние успешно загружено.\n";
        } else {
            std::cout << "Не удалось загрузить состояние. "
                         "Текущие данные не изменены.\n";
        }
        break;

    case 10:
        if (Storage::createReport(halls, catalog)) {
            std::cout << "Отчёт создан: data/report.txt\n";
        } else {
            std::cout << "Не удалось создать отчёт. Подробности — в журнале.\n";
        }
        break;

    case 0:
        Storage::save(halls, catalog);
        Storage::log("Пользователь завершил работу программы.");
        running = false;
        std::cout << "Программа завершена.\n";
        break;

    default:
        std::cout << "Такого пункта меню нет.\n";
        Storage::log(
            "ОШИБКА: пользователь выбрал несуществующий пункт главного меню.");
    }
}

}

void MainMenu::run() {
    bool running = true;

    while (running) {
        int choice = -1;

        std::cout << "\n========== ТЕАТР ==========\n";
        std::cout << "1. Просмотреть каталог спектаклей\n";
        std::cout << "2. Управление залами\n";
        std::cout << "3. Сравнить спектакли\n";
        std::cout << "4. Добавить спектакль в каталог\n";
        std::cout << "5. Создать зал\n";
        std::cout << "6. Демонстрация полиморфизма\n";
        std::cout << "7. Работа с коллекцией спектаклей\n";
        std::cout << "8. Сохранить состояние\n";
        std::cout << "9. Загрузить состояние\n";
        std::cout << "10. Сформировать текстовый отчёт\n";
        std::cout << "0. Выход\n";
        std::cout << "Выберите действие: ";

        std::string choiceLine;

        if (!std::getline(std::cin >> std::ws, choiceLine)) {
            std::cout << "Ошибка чтения ввода.\n";
            Storage::log(
                "ОШИБКА: не удалось прочитать пункт главного меню.");
            continue;
        }

        int parsedChoice = 0;

        const char* begin = choiceLine.data();
        const char* end = begin + choiceLine.size();

        const auto parseResult =
            std::from_chars(begin, end, parsedChoice);

        if (choiceLine.empty() ||
            parseResult.ec != std::errc{} ||
            parseResult.ptr != end) {

            std::cout << "Ошибка ввода. Введите только целое число "
                         "без дополнительных символов.\n";

            Storage::log(
                "ОШИБКА ввода: некорректный пункт главного меню: "
                + choiceLine);

            continue;
        }

        choice = parsedChoice;

        try {
            processMainMenuChoice(
                choice, halls, catalog, running);
        }
        catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';
            Storage::log(std::string("ОШИБКА данных: ") + e.what());
        }
        catch (const DuplicateHallException& e) {
            std::cout << "Ошибка создания зала: " << e.what() << '\n';
            Storage::log(
                std::string("ОШИБКА создания зала: ") + e.what());
        }
        catch (const CapacityExceededException& e) {
            std::cout << "Превышена вместимость зала: "
                      << e.what() << '\n';
            Storage::log(
                std::string("ОШИБКА вместимости: ") + e.what());
        }
        catch (const NotFoundException& e) {
            std::cout << "Элемент не найден: " << e.what() << '\n';
            Storage::log(std::string("ОШИБКА поиска: ") + e.what());
        }
        catch (const OutOfRangeException& e) {
            std::cout << "Выход за границы коллекции: "
                      << e.what() << '\n';
            Storage::log(std::string("ОШИБКА индекса: ") + e.what());
        }
        catch (const InvalidOperationException& e) {
            std::cout << "Недопустимая операция: " << e.what() << '\n';
            Storage::log(
                std::string("ОШИБКА операции: ") + e.what());
        }
        catch (const std::exception& e) {
            std::cout << "Непредвиденная ошибка: " << e.what() << '\n';
            Storage::log(
                std::string("НЕПРЕДВИДЕННАЯ ОШИБКА: ") + e.what());
        }
    }
}

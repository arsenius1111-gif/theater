#include "MainMenu.h"
#include "HallMenu.h"
#include "PerformanceMenu.h"
#include "FileMenu.h"
#include "STLMenu.h"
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
#include "../../Exceptions/FileOperationException.h"

#include <filesystem>
#include <format>
#include <iostream>
#include <ios>
#include <limits>
#include <memory>
#include <system_error>

MainMenu::MainMenu() {
    std::error_code error;
    const auto workingDirectory = std::filesystem::current_path(error);

    Logger::info(
        std::format(
            "Программа запущена. Рабочая папка: {}; каталог данных: {}",
            error ? "не удалось определить" : workingDirectory.string(),
            DataPaths::directory
        )
    );

    if (!Storage::ensureDataFiles()) {
        throw FileOperationException("Не удалось подготовить папку и служебные файлы.");
    }

    const bool stateExists = std::filesystem::exists(DataPaths::state, error);
    if (error) {
        throw FileOperationException("Не удалось проверить файл сохранённого состояния.");
    }

    if (!stateExists) {
        initDatabase();
        if (!Storage::save(halls, catalog)) {
            throw FileOperationException("Не удалось создать начальное состояние театра.");
        }
        Logger::info("Создана начальная база данных.");
        return;
    }

    if (Storage::load(halls, catalog)) {
        return;
    }

    // Повреждённый файл Storage уже перенёс в отдельную .broken-копию.
    // Если исходный путь всё ещё существует, это ошибка доступа/ФС,
    // поэтому нельзя молча перезаписывать его начальными данными.
    if (const bool sourceStillExists = std::filesystem::exists(DataPaths::state, error);
        error || sourceStillExists) {
        throw FileOperationException(
            "Не удалось безопасно загрузить сохранённое состояние. "
            "Исходный файл не был заменён; проверьте журнал."
        );
    }

    std::cout << "Повреждённое состояние изолировано. Создана начальная база данных.\n";
    initDatabase();
    if (!Storage::save(halls, catalog)) {
        throw FileOperationException("Не удалось сохранить начальную базу данных.");
    }
    Logger::warning("После изоляции повреждённого файла создана начальная база данных.");
}

void MainMenu::clearInput() const {
    std::cin.clear();
    std::cin.ignore(
        (std::numeric_limits<std::streamsize>::max)(),
        '\n'
    );
}

void MainMenu::initDatabase() {
    halls.clear();
    catalog.clear();

    halls.emplace(1, 100);
    halls.emplace(2, 50);

    catalog.add(std::make_shared<Opera>(
        "Гамлет", "Уильям Шекспир", 150, 16, true
    ));

    catalog.add(std::make_shared<Ballet>(
        "Щелкунчик", "Пётр Чайковский", 120, 6, 24
    ));

    catalog.add(std::make_shared<Musical>(
        "Ревизор", "Николай Гоголь", 140, 12, false
    ));

    catalog.add(std::make_shared<Opera>(
        "Мастер и Маргарита", "Михаил Булгаков", 180, 16, false
    ));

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
    std::cout << "9. Обработка каталога спектаклей\n";
    std::cout << "0. Выход\n";
    std::cout << "Выберите действие: ";
}

void finishWork(const Collection<Hall>& halls, const Catalog& catalog) {
    if (!Storage::save(halls, catalog)) {
        std::cout << "Не удалось сохранить состояние при выходе. Проверьте журнал.\n";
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
        Logger::info("Открыт каталог спектаклей.");
        PerformanceMenu::showAll(catalog);
        break;
    case 2:
        Logger::info("Открыто управление залами.");
        HallMenu::manage(halls, catalog);
        Storage::save(halls, catalog);
        break;
    case 3:
        Logger::info("Запущено сравнение спектаклей.");
        PerformanceMenu::compare(catalog);
        break;
    case 4:
        Logger::info("Выбрано добавление спектакля.");
        PerformanceMenu::create(catalog);
        Storage::save(halls, catalog);
        break;
    case 5:
        Logger::info("Выбрано создание зала.");
        HallMenu::create(halls);
        Storage::save(halls, catalog);
        break;
    case 6:
        Logger::info("Открыта демонстрация полиморфизма.");
        PerformanceMenu::showInheritanceDemo();
        break;
    case 7:
        Logger::info("Открыто управление коллекцией спектаклей.");
        PerformanceMenu::manageCollection(catalog, halls);
        Storage::save(halls, catalog);
        break;
    case 8:
        FileMenu::run(halls, catalog);
        break;
    case 9:
        Logger::info("Открыта обработка каталога спектаклей.");
        STLMenu::run(halls, catalog);
        if (!Storage::save(halls, catalog)) {
            std::cout << "Не удалось сохранить изменения каталога. Проверьте журнал.\n";
        }
        break;
    case 0:
        Logger::info("Выбран выход из программы.");
        finishWork(halls, catalog);
        running = false;
        break;
    default:
        std::cout << "Такого пункта меню нет.\n";
        Logger::warning(
            std::format("Выбран несуществующий пункт главного меню: {}.", choice)
        );
    }
}

} // namespace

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
        } catch (const InputClosedException&) {
            std::cout << "\nПоток ввода закрыт. Завершение работы.\n";
            Logger::warning("Ввод закрыт, выполняется завершение работы.");
            finishWork(halls, catalog);
            running = false;
        } catch (const InvalidDataException& error) {
            std::cout << "Ошибка данных: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const DuplicateHallException& error) {
            std::cout << "Ошибка создания зала: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const CapacityExceededException& error) {
            std::cout << "Превышена вместимость зала: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const NotFoundException& error) {
            std::cout << "Элемент не найден: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const OutOfRangeException& error) {
            std::cout << "Выход за границы коллекции: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const InvalidOperationException& error) {
            std::cout << "Недопустимая операция: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const FileOperationException& error) {
            std::cout << "Ошибка файловой операции: " << error.what() << '\n';
            Logger::exception("Главное меню", error);
        } catch (const std::filesystem::filesystem_error& error) {
            std::cout << "Ошибка файловой системы. Проверьте журнал.\n";
            Logger::exception("Главное меню", error);
        } catch (const std::ios_base::failure& error) {
            std::cout << "Ошибка файлового потока. Проверьте журнал.\n";
            Logger::exception("Главное меню", error);
        } catch (const std::format_error& error) {
            std::cout << "Ошибка форматирования данных. Проверьте журнал.\n";
            Logger::exception("Главное меню", error);
        }
    }
}

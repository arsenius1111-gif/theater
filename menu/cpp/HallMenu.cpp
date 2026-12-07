
#include "HallMenu.h"
#include "../../include/Storage.h"
#include "../../include/InputValidation.h"

#include <charconv>
#include <iostream>
#include <memory>
#include <string>

#include "../../Exceptions/InvalidDataException.h"
#include "../../Exceptions/DuplicateHallException.h"
#include "../../Exceptions/CapacityExceededException.h"
#include "../../Exceptions/NotFoundException.h"
#include "../../Exceptions/InvalidOperationException.h"
#include "../../Exceptions/OutOfRangeException.h"

namespace {

bool readNumber(int& value) {
    std::string line;

    if (!std::getline(std::cin >> std::ws, line)) {
        Storage::log(
            "ОШИБКА ввода: не удалось прочитать число в меню залов.");
        return false;
    }

    line = trimText(line);

    if (line.empty()) {
        std::cout << "Ошибка ввода. Введите целое число.\n";
        Storage::log(
            "ОШИБКА ввода: пустое значение вместо числа в меню залов.");
        return false;
    }

    int parsed = 0;

    const char* begin = line.data();
    const char* end = begin + line.size();

    const auto result = std::from_chars(begin, end, parsed);

    if (result.ec != std::errc{} || result.ptr != end) {
        std::cout << "Ошибка ввода. Введите только целое число "
                     "без дополнительных символов.\n";

        Storage::log(
            "ОШИБКА ввода: некорректное числовое значение в меню залов: "
            + line);

        return false;
    }

    value = parsed;
    return true;
}

bool selectHall(const Collection<Hall>& halls, int& index) {
    if (halls.empty()) {
        std::cout << "Залов пока нет.\n";
        return false;
    }

    std::cout << "\nДоступные залы:\n";

    for (std::size_t i = 0; i < halls.size(); ++i) {
        std::cout << i + 1 << ". Зал №"
                  << halls[i].getNumber()
                  << ", вместимость: "
                  << halls[i].getCapacity() << '\n';
    }

    std::cout << "Выберите номер зала: ";

    if (!readNumber(index)) {
        return false;
    }

    if (index < 1 || index > static_cast<int>(halls.size())) {
        std::cout << "Такого зала нет.\n";
        Storage::log("ОШИБКА: выбран несуществующий зал.");
        return false;
    }

    --index;
    return true;
}

bool selectPerformance(
    const Collection<std::shared_ptr<Performance>>& catalog,
    int& index
) {
    if (catalog.empty()) {
        std::cout << "Каталог спектаклей пуст.\n";
        return false;
    }

    std::cout << "\nКаталог спектаклей:\n";

    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (catalog[i]) {
            std::cout << i + 1 << ". "
                      << catalog[i]->getTitle() << " — "
                      << catalog[i]->getDuration() << " мин. ("
                      << catalog[i]->getType() << ")\n";
        }
    }

    std::cout << "Выберите номер спектакля: ";

    if (!readNumber(index)) {
        return false;
    }

    if (index < 1 || index > static_cast<int>(catalog.size())) {
        std::cout << "Такого спектакля нет.\n";
        Storage::log(
            "ОШИБКА: выбран несуществующий спектакль для репертуара.");
        return false;
    }

    --index;

    if (!catalog[static_cast<std::size_t>(index)]) {
        std::cout << "Не удалось получить спектакль.\n";
        Storage::log(
            "ОШИБКА: выбранный элемент каталога не содержит спектакль.");
        return false;
    }

    return true;
}

void sellTickets(Hall& hall) {
    int count = 0;

    std::cout << "Сколько билетов продать: ";

    if (readNumber(count)) {
        hall.sellTickets(count);

        Storage::log(
            "Продажа билетов: зал №"
            + std::to_string(hall.getNumber())
            + ", количество: "
            + std::to_string(count) + ".");
    }
}

void addPerformance(
    Hall& hall,
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    int index = 0;

    if (selectPerformance(catalog, index)) {
        hall += catalog[static_cast<std::size_t>(index)];

        Storage::log(
            "В репертуар зала №"
            + std::to_string(hall.getNumber())
            + " добавлен спектакль: "
            + catalog[static_cast<std::size_t>(index)]->getTitle()
            + ".");
    }
}

void removePerformance(
    Hall& hall,
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    int index = 0;

    if (!selectPerformance(catalog, index)) {
        return;
    }

    const auto& selected =
        catalog[static_cast<std::size_t>(index)];

    if (!selected) {
        std::cout << "Не удалось получить спектакль.\n";
        return;
    }

    const std::string title = selected->getTitle();

    hall -= *selected;

    Storage::log(
        "Из репертуара зала №"
        + std::to_string(hall.getNumber())
        + " удалён спектакль: " + title + ".");
}

void changeCapacity(Hall& hall) {
    int capacity = 0;

    std::cout << "Введите новую вместимость: ";

    if (readNumber(capacity)) {
        hall.setCapacity(capacity);

        Storage::log(
            "Изменена вместимость зала №"
            + std::to_string(hall.getNumber())
            + ": " + std::to_string(capacity) + ".");
    }
}

void showHallMenu() {
    std::cout << "\n1. Показать информацию о зале\n";
    std::cout << "2. Продать билеты\n";
    std::cout << "3. Добавить спектакль в репертуар\n";
    std::cout << "4. Удалить спектакль из репертуара\n";
    std::cout << "5. Изменить вместимость зала\n";
    std::cout << "6. Аналитика зала\n";
    std::cout << "0. Назад\n";
    std::cout << "Выберите действие: ";
}

void processHallChoice(
    int choice,
    Hall& hall,
    const Collection<std::shared_ptr<Performance>>& catalog,
    bool& running
) {
    switch (choice) {
    case 1:
        hall.displayFullInfo();

        Storage::log(
            "Просмотрена информация о зале №"
            + std::to_string(hall.getNumber()) + ".");
        break;

    case 2:
        sellTickets(hall);
        break;

    case 3:
        addPerformance(hall, catalog);
        break;

    case 4:
        removePerformance(hall, catalog);
        break;

    case 5:
        changeCapacity(hall);
        break;

    case 6:
        printHallAnalytics(hall);

        Storage::log(
            "Просмотрена аналитика зала №"
            + std::to_string(hall.getNumber()) + ".");
        break;

    case 0:
        running = false;
        break;

    default:
        std::cout << "Такого пункта меню нет.\n";
        Storage::log(
            "ОШИБКА: выбран несуществующий пункт меню зала.");
    }
}

}

void HallMenu::create(Collection<Hall>& halls) {
    try {
        int number = 0;
        int capacity = 0;

        std::cout << "\n========== СОЗДАНИЕ ЗАЛА ==========\n";
        std::cout << "Введите номер зала: ";

        if (!readNumber(number)) {
            return;
        }

        if (number <= 0) {
            throw InvalidDataException(
                "Номер зала должен быть положительным.");
        }

        for (const Hall& hall : halls) {
            if (hall.getNumber() == number) {
                throw DuplicateHallException(
                    "Зал с таким номером уже существует.");
            }
        }

        std::cout << "Введите вместимость зала: ";

        if (!readNumber(capacity)) {
            return;
        }

        if (capacity <= 0) {
            throw InvalidDataException(
                "Вместимость зала должна быть положительной.");
        }

        halls.emplace(number, capacity);

        std::cout << "Зал успешно создан.\n";

        Storage::log(
            "Создан зал №" + std::to_string(number)
            + " вместимостью " + std::to_string(capacity) + ".");

    } catch (const DuplicateHallException& e) {
        std::cout << "Ошибка создания зала: "
                  << e.what() << '\n';

        Storage::log(
            std::string("ОШИБКА создания зала: ") + e.what());

    } catch (const InvalidDataException& e) {
        std::cout << "Некорректные данные: "
                  << e.what() << '\n';

        Storage::log(
            std::string("ОШИБКА данных при создании зала: ")
            + e.what());
    }
}

void HallMenu::manage(
    Collection<Hall>& halls,
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    int index = 0;

    if (!selectHall(halls, index)) {
        return;
    }

    Hall& hall = halls[static_cast<std::size_t>(index)];

    bool running = true;

    while (running) {
        int choice = -1;

        std::cout << "\n========== УПРАВЛЕНИЕ ЗАЛОМ №"
                  << hall.getNumber() << " ==========\n";

        showHallMenu();

        if (!readNumber(choice)) {
            continue;
        }

        try {
            processHallChoice(choice, hall, catalog, running);

        } catch (const CapacityExceededException& e) {
            std::cout << "Ошибка вместимости: "
                      << e.what() << '\n';

            Storage::log(
                std::string("ОШИБКА продажи билетов: ") + e.what());

        } catch (const InvalidDataException& e) {
            std::cout << "Некорректные данные: "
                      << e.what() << '\n';

            Storage::log(
                std::string("ОШИБКА данных в меню зала: ") + e.what());

        } catch (const InvalidOperationException& e) {
            std::cout << "Недопустимая операция: "
                      << e.what() << '\n';

            Storage::log(
                std::string("ОШИБКА операции с залом: ") + e.what());

        } catch (const NotFoundException& e) {
            std::cout << "Элемент не найден: "
                      << e.what() << '\n';

            Storage::log(
                std::string("ОШИБКА поиска спектакля в репертуаре: ")
                + e.what());

        } catch (const OutOfRangeException& e) {
            std::cout << "Выход за границы коллекции: "
                      << e.what() << '\n';

            Storage::log(
                std::string("ОШИБКА индекса в меню зала: ") + e.what());
        }
    }
}

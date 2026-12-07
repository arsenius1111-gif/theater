#include "HallMenu.h"

#include "../../include/InputReader.h"
#include "../../include/InputValidation.h"
#include "../../include/Logger.h"

#include "../../Exceptions/InvalidDataException.h"
#include "../../Exceptions/DuplicateHallException.h"
#include "../../Exceptions/CapacityExceededException.h"
#include "../../Exceptions/NotFoundException.h"
#include "../../Exceptions/InvalidOperationException.h"
#include "../../Exceptions/OutOfRangeException.h"

#include <format>
#include <iostream>
#include <memory>
#include <string>

namespace {

bool readNumber(int& value) {
return InputReader::readInteger(value, "меню залов");
}

bool selectHall(const Collection<Hall>& halls, int& index) {
if (halls.empty()) {
std::cout << "Залов пока нет.\n";
Logger::warning("Управление залами: залов пока нет.");
return false;
}

std::cout << "\nДоступные залы:\n";

for (std::size_t i = 0; i < halls.size(); ++i) {
    std::cout << std::format(
        "{}. Зал №{}, вместимость: {}\n",
        i + 1,
        halls[i].getNumber(),
        halls[i].getCapacity()
    );
}

std::cout << "Выберите номер зала: ";

if (!readNumber(index)) {
    return false;
}

if (index < 1 || index > static_cast<int>(halls.size())) {
    std::cout << "Такого зала нет.\n";
    Logger::warning(
        std::format("Выбран несуществующий зал: {}.", index)
    );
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
Logger::warning("Выбор спектакля: каталог пуст.");
return false;
}

std::cout << "\nКаталог спектаклей:\n";

for (std::size_t i = 0; i < catalog.size(); ++i) {
    if (!catalog[i]) {
        continue;
    }

    std::cout << std::format(
        "{}. {} — {} мин. ({})\n",
        i + 1,
        catalog[i]->getTitle(),
        catalog[i]->getDuration(),
        catalog[i]->getType()
    );
}

std::cout << "Выберите номер спектакля: ";

if (!readNumber(index)) {
    return false;
}

if (index < 1 || index > static_cast<int>(catalog.size())) {
    std::cout << "Такого спектакля нет.\n";
    Logger::warning(
        std::format(
            "Выбран несуществующий спектакль для репертуара: {}.",
            index
        )
    );
    return false;
}

--index;

if (!catalog[static_cast<std::size_t>(index)]) {
    std::cout << "Не удалось получить спектакль.\n";
    Logger::error(
        "Выбранный элемент каталога не содержит спектакль."
    );
    return false;
}

return true;
}

void sellTickets(Hall& hall) {
int count = 0;

std::cout << "Сколько билетов продать: ";

if (!readNumber(count)) {
    return;
}

hall.sellTickets(count);

Logger::info(
    std::format(
        "Продажа билетов: зал №{}, продано {}, всего продано {} из {}.",
        hall.getNumber(),
        count,
        hall.getTicketsSold(),
        hall.getCapacity()
    )
);
}

void addPerformance(
Hall& hall,
const Collection<std::shared_ptr<Performance>>& catalog
) {
int index = 0;

if (!selectPerformance(catalog, index)) {
    return;
}

const auto& performance = catalog[static_cast<std::size_t>(index)];

hall += performance;

Logger::info(
    std::format(
        "В репертуар зала №{} добавлен спектакль: {} (в репертуаре: {}).",
        hall.getNumber(),
        performance->getTitle(),
        hall.getPerformances().size()
    )
);
}

void removePerformance(
Hall& hall,
const Collection<std::shared_ptr<Performance>>& catalog
) {
int index = 0;

if (!selectPerformance(catalog, index)) {
    return;
}

const auto& selected = catalog[static_cast<std::size_t>(index)];

if (!selected) {
    std::cout << "Не удалось получить спектакль.\n";
    Logger::error("Выбранный элемент каталога не содержит спектакль.");
    return;
}

const std::string title = selected->getTitle();

hall -= *selected;

Logger::info(
    std::format(
        "Из репертуара зала №{} удалён спектакль: {} (в репертуаре: {}).",
        hall.getNumber(),
        title,
        hall.getPerformances().size()
    )
);
}

void changeCapacity(Hall& hall) {
int capacity = 0;std::cout << "Введите новую вместимость: ";

if (!readNumber(capacity)) {
    return;
}

const int oldCapacity = hall.getCapacity();

hall.setCapacity(capacity);

Logger::info(
    std::format(
        "Изменена вместимость зала №{}: {} -> {}.",
        hall.getNumber(),
        oldCapacity,
        capacity
    )
);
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
Logger::info(
std::format("Просмотрена информация о зале №{}.", hall.getNumber())
);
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
    Logger::info(
        std::format("Просмотрена аналитика зала №{}.", hall.getNumber())
    );
    break;

case 0:
    running = false;
    break;

default:
    std::cout << "Такого пункта меню нет.\n";
    Logger::warning(
        std::format(
            "Выбран несуществующий пункт меню зала №{}: {}.",
            hall.getNumber(),
            choice
        )
    );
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
            "Номер зала должен быть положительным."
        );
    }

    for (const Hall& hall : halls) {
        if (hall.getNumber() == number) {
            throw DuplicateHallException(
                "Зал с таким номером уже существует."
            );
        }
    }

    std::cout << "Введите вместимость зала: ";

    if (!readNumber(capacity)) {
        return;
    }

    if (capacity <= 0) {
        throw InvalidDataException(
            "Вместимость зала должна быть положительной."
        );
    }

    halls.emplace(number, capacity);

    std::cout << "Зал успешно создан.\n";

    Logger::info(
        std::format(
            "Создан зал №{} вместимостью {} (всего залов: {}).",
            number,
            capacity,
            halls.size()
        )
    );

} catch (const DuplicateHallException& e) {
    std::cout << "Ошибка создания зала: " << e.what() << '\n';
    Logger::exception("Создание зала", e);

} catch (const InvalidDataException& e) {
    std::cout << "Некорректные данные: " << e.what() << '\n';
    Logger::exception("Создание зала: некорректные данные", e);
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

Logger::info(
    std::format("Открыто управление залом №{}.", hall.getNumber())
);

bool running = true;

while (running) {
    int choice = -1;

    std::cout << std::format(
        "\n========== УПРАВЛЕНИЕ ЗАЛОМ №{} ==========\n",
        hall.getNumber()
    );

    showHallMenu();

    if (!readNumber(choice)) {
        continue;
    }

    try {
        processHallChoice(choice, hall, catalog, running);

    } catch (const CapacityExceededException& e) {
        std::cout << "Ошибка вместимости: " << e.what() << '\n';
        Logger::exception(
            std::format("Зал №{}: превышена вместимость", hall.getNumber()),
            e
        );

    } catch (const InvalidDataException& e) {
        std::cout << "Некорректные данные: " << e.what() << '\n';
        Logger::exception(
            std::format("Зал №{}: некорректные данные", hall.getNumber()),e
        );

    } catch (const InvalidOperationException& e) {
        std::cout << "Недопустимая операция: " << e.what() << '\n';
        Logger::exception(
            std::format("Зал №{}: недопустимая операция", hall.getNumber()),
            e
        );

    } catch (const NotFoundException& e) {
        std::cout << "Элемент не найден: " << e.what() << '\n';
        Logger::exception(
            std::format(
                "Зал №{}: спектакль не найден в репертуаре",
                hall.getNumber()
            ),
            e
        );

    } catch (const OutOfRangeException& e) {
        std::cout << "Выход за границы коллекции: " << e.what() << '\n';
        Logger::exception(
            std::format("Зал №{}: индекс вне диапазона", hall.getNumber()),
            e
        );
    }
}
}
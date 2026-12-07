#include "PerformanceMenu.h"
#include "Ballet.h"
#include "Musical.h"
#include "Opera.h"

#include "../../include/InputReader.h"
#include "../../include/InputValidation.h"
#include "../../include/Logger.h"

#include "../../Exceptions/InvalidDataException.h"
#include "../../Exceptions/OutOfRangeException.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace {

using PerformancePtr = std::shared_ptr<Performance>;
using Catalog = Collection<PerformancePtr>;

bool readChoice(int& choice) {
    return InputReader::readInteger(choice, "меню спектаклей");
}

std::string readValidatedTitle(std::string_view prompt) {
    std::string title;

    std::cout << prompt;
    std::getline(std::cin, title);

    title = trimText(title);

    if (!isValidText(title, 150)) {
        throw InvalidDataException(
            "Название спектакля не должно быть пустым "
            "или содержать недопустимые символы."
        );
    }

    return title;
}

std::string readValidatedDirector() {
    std::string director;

    std::cout << "Введите режиссёра: ";
    std::getline(std::cin, director);

    director = trimText(director);

    if (!isValidPersonName(director)) {
        throw InvalidDataException(
            "Имя режиссёра может содержать только буквы, "
            "пробелы, дефис, апостроф и точку."
        );
    }

    return director;
}

int readPositiveNumber(
    std::string_view prompt,
    std::string_view error
) {
    int value = 0;

    std::cout << prompt;

    if (!readChoice(value)) {
        throw InvalidDataException("Ввод числа был прерван.");
    }

    if (value <= 0) {
        throw InvalidDataException(std::string(error));
    }

    return value;
}

int readNonNegativeNumber(
    std::string_view prompt,
    std::string_view error
) {
    int value = 0;

    std::cout << prompt;

    if (!readChoice(value)) {
        throw InvalidDataException("Ввод числа был прерван.");
    }

    if (value < 0) {
        throw InvalidDataException(std::string(error));
    }

    return value;
}

bool readBooleanChoice(std::string_view prompt) {
    int value = -1;

    std::cout << prompt;

    if (!readChoice(value)) {
        throw InvalidDataException("Ввод значения был прерван.");
    }

    if (value != 0 && value != 1) {
        throw InvalidDataException("Необходимо ввести 1 или 0.");
    }

    return value == 1;
}

PerformancePtr createPerformance() {
    int type = 0;

    std::cout << "\nВыберите тип спектакля:\n";
    std::cout << "1. Балет\n";
    std::cout << "2. Опера\n";
    std::cout << "3. Мюзикл\n";
    std::cout << "Ваш выбор: ";

    if (!readChoice(type)) {
        return nullptr;
    }

    if (type < 1 || type > 3) {
        throw InvalidDataException("Выбран неизвестный тип спектакля.");
    }

    const std::string title = readValidatedTitle("Введите название: ");
    const std::string director = readValidatedDirector();

    const int duration = readPositiveNumber(
        "Введите длительность в минутах: ",
        "Длительность должна быть положительной."
    );

    const int ageRestriction = readNonNegativeNumber(
        "Введите возрастное ограничение: ",
        "Возрастное ограничение не может быть отрицательным."
    );

    switch (type) {
    case 1: {
        const int dancersCount = readPositiveNumber(
            "Введите количество танцоров: ",
            "Количество танцоров должно быть положительным."
        );

        return std::make_shared<Ballet>(
            title,
            director,
            duration,
            ageRestriction,
            dancersCount
        );
    }

    case 2: {
        const bool recitatives = readBooleanChoice(
            "Есть ли речитативы? (1 — да, 0 — нет): "
        );

        return std::make_shared<Opera>(
            title,
            director,
            duration,
            ageRestriction,
            recitatives
        );
    }

    case 3: {
        const bool liveBand = readBooleanChoice(
            "Есть ли живая музыкальная группа? (1 — да, 0 — нет): "
        );

        return std::make_shared<Musical>(
            title,
            director,
            duration,
            ageRestriction,
            liveBand
        );
    }

    default:
        throw InvalidDataException("Выбран неизвестный тип спектакля.");
    }
}

void renamePerformance(Performance& performance) {
    const std::string newTitle =
        readValidatedTitle("Введите новое название: ");

    const std::string oldTitle = performance.getTitle();

    performance.setTitle(newTitle);

    Logger::info(
        std::format(
            "Изменено название спектакля: «{}» -> «{}».",
            oldTitle,
            newTitle
        )
    );

    std::cout << "Название успешно изменено.\n";
}

void showPerformanceManagementMenu(const Performance& performance) {
    std::cout << std::format(
        "\n========== УПРАВЛЕНИЕ: {} ==========\n",
        performance.getType()
    );

    std::cout << "1. Показать информацию\n";
    std::cout << "2. Выполнить специальное действие\n";
    std::cout << "3. Изменить название\n";
    std::cout << "0. Назад\n";
    std::cout << "Ваш выбор: ";
}

void processPerformanceAction(
    int action,
    Performance& performance,
    bool& running
) {
    switch (action) {
    case 1:
        performance.displayInfo();
        break;

    case 2:
        performance.performSpecialAction();
        break;

    case 3:
        renamePerformance(performance);
        break;

    case 0:
        running = false;
        break;

    default:
        std::cout << "Такого пункта меню нет.\n";

        Logger::warning(
            std::format(
                "Выбран несуществующий пункт управления спектаклем: {}.",
                action
            )
        );
    }
}

void managePerformance(Performance& performance) {
    bool running = true;

    while (running) {
        showPerformanceManagementMenu(performance);

        int action = -1;

        if (!readChoice(action)) {
            continue;
        }

        try {
            processPerformanceAction(action, performance, running);
        } catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';

            Logger::exception(
                std::format(
                    "Управление спектаклем «{}»",
                    performance.getTitle()
                ),
                e
            );
        }
    }
}

bool matchesTitle(
    const PerformancePtr& performance,
    std::string_view title
) {
    return performance && performance->getTitle() == title;
}

bool matchesDirector(
    const PerformancePtr& performance,
    std::string_view director
) {
    return performance && performance->getDirector() == director;
}

template <typename Predicate>
void findPerformances(
    const Catalog& catalog,
    std::string_view searchValue,
    Predicate predicate,
    std::string_view description
) {
    std::size_t startIndex = 0;
    bool found = false;

    while (true) {
        const auto result = catalog.findIf(predicate, startIndex);

        if (!result.has_value()) {
            break;
        }

        found = true;

        std::cout << std::format(
            "\nСпектакль найден. Номер: {}\n",
            *result + 1
        );

        catalog.get(*result)->displayInfo();
        startIndex = *result + 1;
    }

    Logger::info(
        std::format(
            "{} «{}»: {}.",
            description,
            searchValue,
            found ? "найден" : "не найден"
        )
    );

    if (!found) {
        std::cout << "Спектакль не найден.\n";
    }
}

void findPerformance(const Catalog& catalog) {
    std::string title;

    std::cout << "Введите название спектакля для поиска: ";
    std::getline(std::cin, title);

    title = trimText(title);

    findPerformances(
        catalog,
        title,
        [&title](const PerformancePtr& performance) {
            return matchesTitle(performance, title);
        },
        "Поиск спектакля по названию"
    );
}

void findPerformanceByDirector(const Catalog& catalog) {
    std::string director;

    std::cout << "Введите имя или фамилию режиссёра: ";
    std::getline(std::cin, director);

    director = trimText(director);

    findPerformances(
        catalog,
        director,
        [&director](const PerformancePtr& performance) {
            return matchesDirector(performance, director);
        },
        "Поиск спектаклей режиссёра"
    );
}

void removeLinkedPerformances(
    Collection<std::shared_ptr<Performance>>& repertoire,
    const PerformancePtr& selected
) {
    while (true) {
        const auto linkedIndex = repertoire.findIf(
            [&selected](const PerformancePtr& item) {
                return item && item.get() == selected.get();
            }
        );

        if (!linkedIndex.has_value()) {
            break;
        }

        repertoire.removeAt(*linkedIndex);
    }
}

void removePerformance(Catalog& catalog, Collection<Hall>& halls) {
    if (catalog.empty()) {
        std::cout << "Коллекция пуста.\n";
        return;
    }

    PerformanceMenu::showAll(catalog);

    int index = 0;

    std::cout << "Введите номер элемента для удаления: ";

    if (!readChoice(index)) {
        return;
    }

    if (index < 1 || index > static_cast<int>(catalog.size())) {
        std::cout << "Неверный номер элемента.\n";

        Logger::warning(
            std::format(
                "Удаление спектакля: неверный номер {}.",
                index
            )
        );
        return;
    }

    const auto selectedIndex =
        static_cast<std::size_t>(index - 1);

    const PerformancePtr selected = catalog[selectedIndex];

    const std::string removedTitle = selected
        ? selected->getTitle()
        : std::string("<пустой элемент>");

    if (selected) {
        for (Hall& hall : halls) {
            removeLinkedPerformances(
                hall.getPerformances(),
                selected
            );
        }
    }

    if (!catalog.removeAt(selectedIndex)) {
        return;
    }

    Logger::info(
        std::format(
            "Удалён спектакль из каталога: {}; связанные записи удалены "
            "из репертуаров залов (осталось спектаклей: {}).",
            removedTitle,
            catalog.size()
        )
    );

    std::cout << "Элемент успешно удалён.\n";
}

void getPerformance(const Catalog& catalog) {
    if (catalog.empty()) {
        std::cout << "Коллекция пуста.\n";
        return;
    }

    int index = 0;

    std::cout << "Введите индекс элемента (начиная с 1): ";

    if (!readChoice(index)) {
        return;
    }

    if (index < 1 || index > static_cast<int>(catalog.size())) {
        throw OutOfRangeException(
            "Указан индекс за пределами коллекции."
        );
    }

    const auto& performance =
        catalog.get(static_cast<std::size_t>(index - 1));

    if (!performance) {
        std::cout << "Элемент не содержит спектакль.\n";

        Logger::error(
            std::format(
                "Элемент каталога не содержит спектакль: индекс {}.",
                index
            )
        );
        return;
    }

    performance->displayInfo();
}

void iterateCollection(const Catalog& catalog) {
    if (catalog.empty()) {
        std::cout << "Коллекция пуста.\n";
        return;
    }

    std::cout << "\nПеребор коллекции с помощью итераторов:\n";

    std::size_t index = 1;

    std::ranges::for_each(
        catalog,
        [&index](const PerformancePtr& performance) {
            std::cout << std::format("\nЭлемент {}:\n", index++);

            if (performance) {
                performance->displayInfo();
            } else {
                std::cout << "Пустой элемент.\n";
            }
        }
    );
}

void showCollectionMenu() {
    std::cout << "\n========== РАБОТА С КОЛЛЕКЦИЕЙ ==========\n";
    std::cout << "1. Показать все элементы\n";
    std::cout << "2. Добавить элемент\n";
    std::cout << "3. Найти спектакль по названию\n";
    std::cout << "4. Найти спектакль по режиссеру\n";
    std::cout << "5. Удалить элемент по номеру\n";
    std::cout << "6. Получить элемент по индексу\n";
    std::cout << "7. Показать размер коллекции\n";
    std::cout << "8. Перебрать элементы итераторами\n";
    std::cout << "0. Назад\n";
    std::cout << "Ваш выбор: ";
}

void processCollectionChoice(
    int choice,
    Catalog& catalog,
    Collection<Hall>& halls,
    bool& running
) {
    switch (choice) {
    case 1:
        PerformanceMenu::showAll(catalog);
        break;

    case 2:
        PerformanceMenu::create(catalog);
        break;

    case 3:
        findPerformance(catalog);
        break;

    case 4:
        findPerformanceByDirector(catalog);
        break;

    case 5:
        removePerformance(catalog, halls);
        break;

    case 6:
        getPerformance(catalog);
        break;

    case 7:
        std::cout << std::format(
            "Количество элементов в коллекции: {}\n",
            catalog.size()
        );
        break;

    case 8:
        iterateCollection(catalog);
        break;

    case 0:
        running = false;
        break;

    default:
        std::cout << "Такого пункта меню нет.\n";

        Logger::warning(
            std::format(
                "Выбран несуществующий пункт коллекции: {}.",
                choice
            )
        );
    }
}

void showInheritanceMenu() {
    std::cout << "\n========== РАБОТА СО СПЕКТАКЛЯМИ ==========\n";
    std::cout << "1. Выбрать балет\n";
    std::cout << "2. Выбрать оперу\n";
    std::cout << "3. Выбрать мюзикл\n";
    std::cout << "0. Назад\n";
    std::cout << "Ваш выбор: ";
}

void processInheritanceChoice(
    int choice,
    const Collection<PerformancePtr>& performances,
    bool& running
) {
    if (choice == 0) {
        running = false;
        return;
    }

    if (choice < 1 || choice > 3) {
        std::cout << "Такого пункта меню нет.\n";

        Logger::warning(
            std::format(
                "Выбран несуществующий пункт демонстрации: {}.",
                choice
            )
        );
        return;
    }

    const auto& performance =
        performances.get(static_cast<std::size_t>(choice - 1));

    if (performance) {
        managePerformance(*performance);
    }
}

}

void PerformanceMenu::showAll(const Catalog& catalog) {
    std::cout << "\n========== КАТАЛОГ СПЕКТАКЛЕЙ ==========\n";

    if (catalog.empty()) {
        std::cout << "Каталог пуст.\n";
        return;
    }

    std::size_t index = 1;

    for (const auto& performance : catalog) {
        std::cout << std::format("\n{}.\n", index++);

        if (performance) {
            performance->displayInfo();
        } else {
            std::cout << "Пустой элемент.\n";
        }
    }
}

void PerformanceMenu::create(Catalog& catalog) {
    std::cout << "\n========== ДОБАВЛЕНИЕ СПЕКТАКЛЯ ==========\n";

    try {
        PerformancePtr performance = createPerformance();

        if (!performance) {
            std::cout << "Спектакль не добавлен.\n";

            Logger::warning(
                "Добавление спектакля отменено из-за ввода."
            );
            return;
        }

        const std::string createdTitle = performance->getTitle();

        catalog.add(std::move(performance));

        const auto& added = catalog.get(catalog.size() - 1);

        Logger::info(
            std::format(
                "Добавлен спектакль в каталог: {} (тип: {}, длительность: "
                "{} мин., всего спектаклей: {}).",
                createdTitle,
                added->getType(),
                added->getDuration(),
                catalog.size()
            )
        );

        std::cout << "Спектакль добавлен в каталог.\n";

    } catch (const InvalidDataException& e) {
        std::cout << "Ошибка создания спектакля: " << e.what() << '\n';
        Logger::exception("Создание спектакля", e);
    }
}

void PerformanceMenu::compare(const Catalog& catalog) {
    if (catalog.size() < 2) {
        std::cout << "Для сравнения нужны минимум два спектакля.\n";

        Logger::warning(
            "Сравнение невозможно: в каталоге меньше двух спектаклей."
        );
        return;
    }

    showAll(catalog);

    int firstIndex = 0;
    int secondIndex = 0;

    std::cout << "\nВведите номер первого спектакля: ";

    if (!readChoice(firstIndex)) {
        return;
    }

    std::cout << "Введите номер второго спектакля: ";

    if (!readChoice(secondIndex)) {
        return;
    }

    if (const auto catalogSize = static_cast<int>(catalog.size());
        firstIndex < 1 || firstIndex > catalogSize ||
        secondIndex < 1 || secondIndex > catalogSize) {
        std::cout << "Указан неверный номер спектакля.\n";

        Logger::warning(
            std::format(
                "Сравнение спектаклей: неверные номера {} и {}.",
                firstIndex,
                secondIndex
            )
        );
        return;
    }

    const auto& first =
        catalog.get(static_cast<std::size_t>(firstIndex - 1));

    const auto& second =
        catalog.get(static_cast<std::size_t>(secondIndex - 1));

    if (!first || !second) {
        std::cout << "Не удалось сравнить спектакли.\n";
        Logger::error("Сравнение спектаклей: элемент каталога пуст.");
        return;
    }

    Logger::info(
        std::format(
            "Сравнение спектаклей: «{}» и «{}».",
            first->getTitle(),
            second->getTitle()
        )
    );

    std::cout << "\nРезультат сравнения:\n";

    if (*first == *second) {
        std::cout << "Спектакли имеют одинаковое название.\n";
    } else {
        std::cout << "Названия спектаклей различаются.\n";
    }

    if (*first < *second) {
        std::cout << "Первый спектакль короче второго.\n";
    } else if (*first > *second) {
        std::cout << "Первый спектакль длиннее второго.\n";
    } else {
        std::cout << "Длительности спектаклей равны.\n";
    }
}

void PerformanceMenu::showInheritanceDemo() {
    Collection<PerformancePtr> performances;

    performances.add(std::make_shared<Ballet>(
        "Лебединое озеро",
        "Мариус Петипа",
        140,
        6,
        24
    ));

    performances.add(std::make_shared<Opera>(
        "Евгений Онегин",
        "Константин Сергеев",
        160,
        12,
        true
    ));

    performances.add(std::make_shared<Musical>(
        "Чикаго",
        "Боб Фосси",
        150,
        16,
        true
    ));

    bool running = true;

    while (running) {
        showInheritanceMenu();

        int choice = -1;

        if (!readChoice(choice)) {
            continue;
        }

        processInheritanceChoice(choice, performances, running);
    }
}

void PerformanceMenu::manageCollection(
    Catalog& catalog,
    Collection<Hall>& halls
) {
    bool running = true;

    while (running) {
        showCollectionMenu();

        int choice = -1;

        if (!readChoice(choice)) {
            continue;
        }

        try {
            processCollectionChoice(choice, catalog, halls, running);

        } catch (const OutOfRangeException& e) {
            std::cout << "Ошибка индекса: " << e.what() << '\n';

            Logger::exception(
                "Коллекция спектаклей: индекс",
                e
            );

        } catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';

            Logger::exception(
                "Коллекция спектаклей: данные",
                e
            );
        }
    }
}
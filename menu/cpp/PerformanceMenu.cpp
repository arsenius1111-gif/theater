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
#include <iostream>
#include <memory>
#include <ranges>
#include <string>
#include <utility>

namespace {

bool readChoice(int& choice) {
    return InputReader::readInteger(choice, "меню спектаклей");
}

std::shared_ptr<Performance> createPerformance() {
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
        throw InvalidDataException(
            "Выбран неизвестный тип спектакля.");
    }

    std::string title;
    std::string director;

    int duration = 0;
    int ageRestriction = 0;

    std::cout << "Введите название: ";
    std::getline(std::cin, title);

    title = trimText(title);

    if (!isValidText(title, 150)) {
        throw InvalidDataException(
            "Название спектакля не должно быть пустым "
            "или содержать недопустимые символы.");
    }

    std::cout << "Введите режиссёра: ";
    std::getline(std::cin, director);

    director = trimText(director);

    if (!isValidPersonName(director)) {
        throw InvalidDataException(
            "Имя режиссёра может содержать только буквы, "
            "пробелы, дефис, апостроф и точку.");
    }

    std::cout << "Введите длительность в минутах: ";

    if (!readChoice(duration)) {
        return nullptr;
    }

    if (duration <= 0) {
        throw InvalidDataException(
            "Длительность должна быть положительной.");
    }

    std::cout << "Введите возрастное ограничение: ";

    if (!readChoice(ageRestriction)) {
        return nullptr;
    }

    if (ageRestriction < 0) {
        throw InvalidDataException(
            "Возрастное ограничение не может быть отрицательным.");
    }

    switch (type) {
    case 1: {
        int dancersCount = 0;

        std::cout << "Введите количество танцоров: ";

        if (!readChoice(dancersCount)) {
            return nullptr;
        }

        if (dancersCount <= 0) {
            throw InvalidDataException(
                "Количество танцоров должно быть положительным.");
        }

        return std::make_shared<Ballet>(
            title, director, duration,
            ageRestriction, dancersCount);
    }

    case 2: {
        int recitatives = 0;

        std::cout << "Есть ли речитативы? (1 — да, 0 — нет): ";

        if (!readChoice(recitatives)) {
            return nullptr;
        }

        if (recitatives != 0 && recitatives != 1) {
            throw InvalidDataException(
                "Необходимо ввести 1 или 0.");
        }

        return std::make_shared<Opera>(
            title, director, duration,
            ageRestriction, recitatives == 1);
    }

    case 3: {
        int liveBand = 0;

        std::cout
            << "Есть ли живая музыкальная группа? (1 — да, 0 — нет): ";

        if (!readChoice(liveBand)) {
            return nullptr;
        }

        if (liveBand != 0 && liveBand != 1) {
            throw InvalidDataException(
                "Необходимо ввести 1 или 0.");
        }

        return std::make_shared<Musical>(
            title, director, duration,
            ageRestriction, liveBand == 1);
    }

    default:
        throw InvalidDataException(
            "Выбран неизвестный тип спектакля.");
    }
}

void managePerformance(Performance& performance) {
    bool running = true;

    while (running) {
        std::cout << "\n========== УПРАВЛЕНИЕ: "
                  << performance.getType() << " ==========\n";

        std::cout << "1. Показать информацию\n";
        std::cout << "2. Выполнить специальное действие\n";
        std::cout << "3. Изменить название\n";
        std::cout << "0. Назад\n";
        std::cout << "Ваш выбор: ";

        int action = -1;

        if (!readChoice(action)) {
            continue;
        }

        try {
            switch (action) {
            case 1:
                performance.displayInfo();
                break;

            case 2:
                performance.performSpecialAction();
                break;

            case 3: {
                std::string title;

                std::cout << "Введите новое название: ";
                std::getline(std::cin, title);

                title = trimText(title);

                if (!isValidText(title, 150)) {
                    throw InvalidDataException(
                        "Название не должно быть пустым "
                        "или содержать недопустимые символы.");
                }

                const std::string oldTitle = performance.getTitle();

                performance.setTitle(title);

                Logger::info(
                    "Изменено название спектакля: «" + oldTitle
                    + "» -> «" + title + "».");

                std::cout << "Название успешно изменено.\n";
                break;
            }

            case 0:
                running = false;
                break;

            default:
                std::cout << "Такого пункта меню нет.\n";
                Logger::warning(
                    "Выбран несуществующий пункт управления спектаклем: "
                    + std::to_string(action) + ".");
            }
        }
        catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';

            Logger::exception(
                "Управление спектаклем «" + performance.getTitle() + "»", e);
        }
    }
}

void findPerformance(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    std::string title;

    std::cout << "Введите название спектакля для поиска: ";
    std::getline(std::cin, title);

    title = trimText(title);

    std::size_t startIndex = 0;
    bool found = false;

    auto result = catalog.findIf(
        [&title](const std::shared_ptr<Performance>& performance) {
            return performance &&
                   performance->getTitle() == title;
        },
        startIndex
    );

    while (result.has_value()) {
        found = true;

        std::cout << "\nСпектакль найден. Номер: "
                  << *result + 1 << "\n";

        catalog.get(*result)->displayInfo();

        startIndex = *result + 1;

        result = catalog.findIf(
            [&title](const std::shared_ptr<Performance>& performance) {
                return performance &&
                       performance->getTitle() == title;
            },
            startIndex
        );
    }

    Logger::info(
        "Поиск спектакля по названию «" + title + "»: "
        + (found ? "найден." : "не найден."));

    if (!found) {
        std::cout << "Спектакль не найден.\n";
    }
}

void findPerformanceByDirector(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    std::string director;

    std::cout << "Введите имя или фамилию режиссёра: ";
    std::getline(std::cin, director);

    director = trimText(director);

    std::size_t startIndex = 0;
    bool found = false;

    while (true) {
        const auto result = catalog.findIf(
            [&director](const std::shared_ptr<Performance>& performance) {
                return performance &&
                       performance->getDirector() == director;
            },
            startIndex
        );

        if (!result.has_value()) {
            break;
        }

        std::cout << "\nСпектакль найден. Номер: "
                  << *result + 1 << "\n";

        catalog.get(*result)->displayInfo();

        found = true;
        startIndex = *result + 1;
    }

    Logger::info(
        "Поиск спектаклей режиссёра «" + director + "»: "
        + (found ? "найдены." : "не найдены."));

    if (!found) {
        std::cout << "Спектакли данного режиссёра не найдены.\n";
    }
}

void removePerformance(
    Collection<std::shared_ptr<Performance>>& catalog,
    Collection<Hall>& halls
) {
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

    if (index < 1 ||
        index > static_cast<int>(catalog.size())) {
        std::cout << "Неверный номер элемента.\n";
        Logger::warning(
            "Удаление спектакля: неверный номер " + std::to_string(index) + ".");
        return;
    }

    const auto selected =
        catalog[static_cast<std::size_t>(index - 1)];

    const std::string removedTitle = selected
        ? selected->getTitle()
        : std::string("<пустой элемент>");

    // Сначала удаляем связи из репертуаров залов,
    // затем сам объект из каталога.
    if (selected) {
        for (Hall& hall : halls) {
            auto& repertoire = hall.getPerformances();

            while (true) {
                const auto linkedIndex = repertoire.findIf(
                    [&selected](
                        const std::shared_ptr<Performance>& item
                    ) {
                        return item &&
                               item.get() == selected.get();
                    });

                if (!linkedIndex.has_value()) {
                    break;
                }

                repertoire.removeAt(*linkedIndex);
            }
        }
    }

    if (catalog.removeAt(
            static_cast<std::size_t>(index - 1))) {

        Logger::info(
            "Удалён спектакль из каталога: " + removedTitle
            + "; связанные записи удалены из репертуаров залов "
            + "(осталось спектаклей: " + std::to_string(catalog.size())
            + ").");

        std::cout << "Элемент успешно удалён.\n";
    }
}

void getPerformance(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    if (catalog.empty()) {
        std::cout << "Коллекция пуста.\n";
        return;
    }

    int index = 0;

    std::cout << "Введите индекс элемента (начиная с 1): ";

    if (!readChoice(index)) {
        return;
    }

    if (index < 1 ||
        index > static_cast<int>(catalog.size())) {
        throw OutOfRangeException(
            "Указан индекс за пределами коллекции.");
    }

    const auto& performance =
        catalog.get(static_cast<std::size_t>(index - 1));

    if (performance) {
        performance->displayInfo();
    } else {
        std::cout << "Элемент не содержит спектакль.\n";
        Logger::error("Элемент каталога не содержит спектакль: индекс "
            + std::to_string(index) + ".");
    }
}

void iterateCollection(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    if (catalog.empty()) {
        std::cout << "Коллекция пуста.\n";
        return;
    }

    std::cout << "\nПеребор коллекции с помощью итераторов:\n";

    std::size_t index = 1;

    std::ranges::for_each(
        catalog,
        [&index](
            const std::shared_ptr<Performance>& performance
        ) {
            std::cout << "\nЭлемент " << index++ << ":\n";

            if (performance) {
                performance->displayInfo();
            }
        });
}

} // namespace

void PerformanceMenu::showAll(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    std::cout << "\n========== КАТАЛОГ СПЕКТАКЛЕЙ ==========\n";

    if (catalog.empty()) {
        std::cout << "Каталог пуст.\n";
        return;
    }

    std::size_t index = 1;

    for (const auto& performance : catalog) {
        std::cout << "\n" << index++ << ".\n";

        if (performance) {
            performance->displayInfo();
        }
    }
}

void PerformanceMenu::create(
    Collection<std::shared_ptr<Performance>>& catalog
) {
    std::cout << "\n========== ДОБАВЛЕНИЕ СПЕКТАКЛЯ ==========\n";

    try {
        std::shared_ptr<Performance> performance =
            createPerformance();

        if (!performance) {
            std::cout << "Спектакль не добавлен.\n";
            Logger::warning("Добавление спектакля отменено из-за ввода.");
            return;
        }

        const std::string createdTitle = performance->getTitle();

        catalog.add(std::move(performance));

        Logger::info(
            "Добавлен спектакль в каталог: " + createdTitle
            + " (тип: " + catalog[catalog.size() - 1]->getType()
            + ", длительность: "
            + std::to_string(catalog[catalog.size() - 1]->getDuration())
            + " мин., всего спектаклей: "
            + std::to_string(catalog.size()) + ").");

        std::cout << "Спектакль добавлен в каталог.\n";

    } catch (const InvalidDataException& e) {
        std::cout << "Ошибка создания спектакля: "
                  << e.what() << '\n';

        Logger::exception("Создание спектакля", e);
    }
}

void PerformanceMenu::compare(
    const Collection<std::shared_ptr<Performance>>& catalog
) {
    if (catalog.size() < 2) {
        std::cout << "Для сравнения нужны минимум два спектакля.\n";
        Logger::warning("Сравнение невозможно: в каталоге меньше двух спектаклей.");
        return;
    }

    showAll(catalog);

    int i1 = 0;
    int i2 = 0;

    std::cout << "\nВведите номер первого спектакля: ";

    if (!readChoice(i1)) {
        return;
    }

    std::cout << "Введите номер второго спектакля: ";

    if (!readChoice(i2)) {
        return;
    }

    if (i1 < 1 || i1 > static_cast<int>(catalog.size()) ||
        i2 < 1 || i2 > static_cast<int>(catalog.size())) {

        std::cout << "Указан неверный номер спектакля.\n";
        Logger::warning(
            "Сравнение спектаклей: неверные номера "
            + std::to_string(i1) + " и " + std::to_string(i2) + ".");
        return;
    }

    const auto& first =
        catalog[static_cast<std::size_t>(i1 - 1)];

    const auto& second =
        catalog[static_cast<std::size_t>(i2 - 1)];

    if (!first || !second) {
        std::cout << "Не удалось сравнить спектакли.\n";
        Logger::error("Сравнение спектаклей: элемент каталога пуст.");
        return;
    }

    Logger::info(
        "Сравнение спектаклей: «" + first->getTitle()
        + "» и «" + second->getTitle() + "».");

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
    Collection<std::shared_ptr<Performance>> performances;

    performances.add(std::make_shared<Ballet>(
        "Лебединое озеро", "Мариус Петипа",
        140, 6, 24));

    performances.add(std::make_shared<Opera>(
        "Евгений Онегин", "Константин Сергеев",
        160, 12, true));

    performances.add(std::make_shared<Musical>(
        "Чикаго", "Боб Фосси",
        150, 16, true));

    bool running = true;

    while (running) {
        std::cout << "\n========== РАБОТА СО СПЕКТАКЛЯМИ ==========\n";
        std::cout << "1. Выбрать балет\n";
        std::cout << "2. Выбрать оперу\n";
        std::cout << "3. Выбрать мюзикл\n";
        std::cout << "0. Назад\n";
        std::cout << "Ваш выбор: ";

        int choice = -1;

        if (!readChoice(choice)) {
            continue;
        }

        if (choice == 0) {
            running = false;
            continue;
        }

        if (choice < 1 || choice > 3) {
            std::cout << "Такого пункта меню нет.\n";
            Logger::warning(
                "Выбран несуществующий пункт демонстрации: "
                + std::to_string(choice) + ".");
            continue;
        }

        const std::shared_ptr<Performance>& performance =
            performances[static_cast<std::size_t>(choice - 1)];

        if (performance) {
            managePerformance(*performance);
        }
    }
}

void PerformanceMenu::manageCollection(
    Collection<std::shared_ptr<Performance>>& catalog,
    Collection<Hall>& halls
) {
    bool running = true;

    while (running) {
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

        int choice = -1;

        if (!readChoice(choice)) {
            continue;
        }

        try {
            switch (choice) {
            case 1:
                showAll(catalog);
                break;

            case 2:
                create(catalog);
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
                std::cout << "Количество элементов в коллекции: "
                          << catalog.size() << "\n";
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
                    "Выбран несуществующий пункт коллекции: "
                    + std::to_string(choice) + ".");
            }
        }
        catch (const OutOfRangeException& e) {
            std::cout << "Ошибка индекса: " << e.what() << '\n';

            Logger::exception("Коллекция спектаклей: индекс", e);
        }
        catch (const InvalidDataException& e) {
            std::cout << "Ошибка данных: " << e.what() << '\n';

            Logger::exception("Коллекция спектаклей: данные", e);
        }
    }
}
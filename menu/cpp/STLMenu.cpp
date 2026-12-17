#include "STLMenu.h"

#include "PerformanceMenu.h"

#include "../../include/InputReader.h"
#include "../../include/InputValidation.h"
#include "../../include/Logger.h"
#include "../../include/PerformanceSTL.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using PerformancePtr = PerformanceSTL::PerformancePtr;
using Catalog = PerformanceSTL::Catalog;
using PerformanceVector = PerformanceSTL::PerformanceVector;

bool readChoice(int& value, std::string_view context) {
    return InputReader::readInteger(value, context);
}

std::string readText(std::string_view prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return trimText(value);
}

bool readOptionalNumber(
    std::string_view prompt,
    std::optional<int>& result
) {
    int value = 0;
    std::cout << prompt;

    if (!readChoice(value, "критерии поиска")) {
        return false;
    }

    if (value < 0) {
        std::cout << "Значение не может быть отрицательным.\n";
        return false;
    }

    if (value == 0) {
        result.reset();
    } else {
        result = value;
    }

    return true;
}

void displayOne(const PerformancePtr& performance) {
    if (performance) {
        performance->displayInfo();
    }
}

void displayResults(const PerformanceVector& results) {
    if (results.empty()) {
        std::cout << "Подходящие спектакли не найдены.\n";
        return;
    }

    std::cout << "\nРезультаты поиска:\n";
    std::ranges::for_each(results, displayOne);
}

void showCatalogWithNumbers(const Catalog& catalog) {
    std::cout << "\n========== КАТАЛОГ СПЕКТАКЛЕЙ ==========";

    if (catalog.empty()) {
        std::cout << "\nКаталог пуст.\n";
        return;
    }

    std::size_t index = 1;
    std::ranges::for_each(
        catalog,
        [&index](const PerformancePtr& performance) {
            std::cout << std::format("\n{}.\n", index++);
            displayOne(performance);
        }
    );
}

void addPerformance(Catalog& catalog) {
    PerformanceMenu::create(catalog);
}

void removePerformance(Catalog& catalog, Collection<Hall>& halls) {
    if (catalog.empty()) {
        std::cout << "Каталог пуст. Удалять нечего.\n";
        return;
    }

    showCatalogWithNumbers(catalog);

    int selectedNumber = 0;
    std::cout << "\nВведите номер спектакля для удаления: ";
    if (!readChoice(selectedNumber, "удаление спектакля")) {
        return;
    }

    if (selectedNumber < 1 ||
        selectedNumber > static_cast<int>(catalog.size())) {
        std::cout << "Такого номера в каталоге нет.\n";
        return;
    }

    const auto selectedIndex = static_cast<std::size_t>(selectedNumber - 1);
    const PerformancePtr selected = catalog[selectedIndex];

    if (!selected) {
        std::cout << "Выбранная запись пуста.\n";
        return;
    }

    const std::string removedTitle = selected->getTitle();

    for (Hall& hall : halls) {
        hall.getPerformances().removeIf(
            [&selected](const PerformancePtr& performance) {
                return performance && performance.get() == selected.get();
            }
        );
    }

    catalog.removeAt(selectedIndex);

    Logger::info(
        std::format(
            "Удалён спектакль «{}»; ссылки из репертуаров залов удалены.",
            removedTitle
        )
    );
    std::cout << "Спектакль удалён из каталога и репертуаров залов.\n";
}

void searchByTitle(const Catalog& catalog) {
    const std::string title = readText("Введите точное название спектакля: ");
    const auto titleIndex = PerformanceSTL::buildTitleIndex(catalog);
    const auto results = PerformanceSTL::findByTitle(titleIndex, title);

    // Поиск показывает полные объекты, а не количество совпадений.
    displayResults(results);
}

void searchByGenre(const Catalog& catalog) {
    const std::string genre = readText("Введите точное название жанра: ");
    const auto groups = PerformanceSTL::groupByGenre(catalog);
    const auto results = PerformanceSTL::findByGenre(groups, genre);

    displayResults(results);
}

void searchByDuration(const Catalog& catalog) {
    int duration = 0;
    std::cout << "Введите длительность в минутах: ";

    if (!readChoice(duration, "поиск по длительности")) {
        return;
    }

    if (duration <= 0) {
        std::cout << "Длительность должна быть положительной.\n";
        return;
    }

    const auto durationIndex = PerformanceSTL::buildDurationIndex(catalog);
    const auto results = PerformanceSTL::findByDuration(durationIndex, duration);
    displayResults(results);
}

void searchBySeveralCriteria(const Catalog& catalog) {
    PerformanceSTL::SearchCriteria criteria;
    criteria.director = readText(
        "Режиссёр или часть имени (пусто — не учитывать критерий): "
    );
    criteria.genre = readText(
        "Жанр (пусто — не учитывать критерий): "
    );

    if (!readOptionalNumber(
            "Минимальная длительность (0 — не учитывать): ",
            criteria.minimumDuration)) {
        return;
    }

    if (!readOptionalNumber(
            "Максимальная длительность (0 — не учитывать): ",
            criteria.maximumDuration)) {
        return;
    }

    if (criteria.minimumDuration.has_value() &&
        criteria.maximumDuration.has_value() &&
        *criteria.minimumDuration > *criteria.maximumDuration) {
        std::cout << "Минимальная длительность не может превышать максимальную.\n";
        return;
    }

    if (criteria.director.empty() && criteria.genre.empty() &&
        !criteria.minimumDuration.has_value() &&
        !criteria.maximumDuration.has_value()) {
        std::cout << "Укажите хотя бы один критерий поиска.\n";
        return;
    }

    const auto results = PerformanceSTL::findByCriteria(catalog, criteria);
    displayResults(results);
}

void sortCatalog(Catalog& catalog) {
    if (catalog.size() < 2) {
        std::cout << "Для сортировки необходимо минимум два спектакля.\n";
        return;
    }

    std::cout << "\nСортировка каталога:\n";
    std::cout << "1. По длительности (по возрастанию)\n";
    std::cout << "2. По длительности (по убыванию)\n";
    std::cout << "3. По названию\n";
    std::cout << "4. По возрастному ограничению\n";
    std::cout << "Ваш выбор: ";

    int choice = 0;
    if (!readChoice(choice, "сортировка каталога")) {
        return;
    }

    switch (choice) {
    case 1:
        PerformanceSTL::sortByDuration(catalog, true);
        break;
    case 2:
        PerformanceSTL::sortByDuration(catalog, false);
        break;
    case 3:
        PerformanceSTL::sortByTitle(catalog);
        break;
    case 4:
        PerformanceSTL::sortByAgeRestriction(catalog);
        break;
    default:
        std::cout << "Неизвестный вариант сортировки.\n";
        return;
    }

    Logger::info("Каталог спектаклей отсортирован.");
    std::cout << "Каталог отсортирован. Новый порядок будет сохранён при выходе из меню.\n";
    showCatalogWithNumbers(catalog);
}

void showDurationExtremes(const Catalog& catalog) {
    const auto statistics = PerformanceSTL::calculateStatistics(catalog);

    if (!statistics.shortest || !statistics.longest) {
        std::cout << "Нет спектаклей для определения минимума и максимума.\n";
        return;
    }

    std::cout << "\nСамый короткий спектакль:\n";
    displayOne(statistics.shortest);

    std::cout << "\nСамый длинный спектакль:\n";
    displayOne(statistics.longest);
}

void showStatistics(const Catalog& catalog) {
    const auto statistics = PerformanceSTL::calculateStatistics(catalog);

    std::cout << "\n========== СТАТИСТИКА КАТАЛОГА =========="
              << "\nВсего спектаклей: " << statistics.total
              << "\nБалетов: " << statistics.balletCount
              << "\nОпер: " << statistics.operaCount
              << "\nМюзиклов: " << statistics.musicalCount
              << "\nСпектаклей длительностью до 120 минут: "
              << statistics.upToTwoHoursCount
              << "\nСпектаклей длительностью от 150 минут: "
              << statistics.longPerformancesCount
              << "\nСуммарная длительность: "
              << statistics.totalDuration << " мин."
              << "\nСредняя длительность: "
              << std::format("{:.1f}", statistics.averageDuration)
              << " мин.\n";

    std::cout << "Уникальные возрастные ограничения: ";
    if (statistics.ageRestrictions.empty()) {
        std::cout << "нет данных";
    } else {
        bool first = true;
        for (const int age : statistics.ageRestrictions) {
            if (!first) {
                std::cout << ", ";
            }
            std::cout << age << '+';
            first = false;
        }
    }
    std::cout << '\n';
}

void showGenreGroups(const Catalog& catalog) {
    const auto groups = PerformanceSTL::groupByGenre(catalog);

    if (groups.empty()) {
        std::cout << "Нет данных для группировки.\n";
        return;
    }

    std::cout << "\n========== ГРУППИРОВКА ПО ЖАНРАМ ==========";
    for (const auto& [genre, performances] : groups) {
        std::cout << std::format("\n\nЖанр: {}\n", genre);
        std::cout << "Спектакли этого жанра:\n";
        std::ranges::for_each(performances, displayOne);
    }
}

void showMenu() {
    std::cout << "\n========== ОБРАБОТКА КАТАЛОГА =========="
              << "\n1. Добавить спектакль"
              << "\n2. Удалить спектакль и убрать его из репертуаров"
              << "\n3. Поиск по названию"
              << "\n4. Поиск по жанру"
              << "\n5. Поиск по длительности"
              << "\n6. Поиск по нескольким критериям"
              << "\n7. Сортировка каталога"
              << "\n8. Минимальная и максимальная длительность"
              << "\n9. Статистика и подсчёт по условиям"
              << "\n10. Группировка по жанру"
              << "\n0. Назад"
              << "\nВыберите действие: ";
}

} // namespace

void STLMenu::run(
    Collection<Hall>& halls,
    Collection<std::shared_ptr<Performance>>& catalog
) {
    Logger::info("Открыто меню обработки каталога.");
    bool running = true;

    while (running) {
        showMenu();

        int choice = -1;
        if (!readChoice(choice, "обработка каталога")) {
            continue;
        }

        switch (choice) {
        case 1:
            addPerformance(catalog);
            break;
        case 2:
            removePerformance(catalog, halls);
            break;
        case 3:
            searchByTitle(catalog);
            break;
        case 4:
            searchByGenre(catalog);
            break;
        case 5:
            searchByDuration(catalog);
            break;
        case 6:
            searchBySeveralCriteria(catalog);
            break;
        case 7:
            sortCatalog(catalog);
            break;
        case 8:
            showDurationExtremes(catalog);
            break;
        case 9:
            showStatistics(catalog);
            break;
        case 10:
            showGenreGroups(catalog);
            break;
        case 0:
            running = false;
            break;
        default:
            std::cout << "Такого пункта меню нет.\n";
            Logger::warning(
                std::format("Выбран неизвестный пункт обработки каталога: {}.", choice)
            );
        }
    }

    Logger::info("Выполнен выход из меню обработки каталога.");
}

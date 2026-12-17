#ifndef THEATER_PERFORMANCE_STL_H
#define THEATER_PERFORMANCE_STL_H

#include "Collection.h"
#include "Performance.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace PerformanceSTL {

using PerformancePtr = std::shared_ptr<Performance>;
using Catalog = Collection<PerformancePtr>;
using PerformanceVector = std::vector<PerformancePtr>;

// Прозрачный хешер позволяет искать std::string-ключ по std::string_view
// без создания временного объекта std::string.
struct TransparentStringHash {
    using is_transparent = void;

    [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
        return std::hash<std::string_view>{}(value);
    }
};

// КОНТЕЙНЕР 1: std::unordered_map.
// Ключ — точное название спектакля; значение — все объекты с таким названием.
// Вектор в значении сохраняет спектакли с повторяющимися названиями.
using TitleIndex = std::unordered_map<
    std::string,
    PerformanceVector,
    TransparentStringHash,
    std::equal_to<>
>;

// КОНТЕЙНЕР 2: std::map.
// Ключ — жанр; значение — все спектакли этого жанра.
// std::less<> включает прозрачное сравнение и упорядочивает ключи.
using GenreGroups = std::map<
    std::string,
    PerformanceVector,
    std::less<>
>;

// КОНТЕЙНЕР 3: std::multimap.
// Ключ — длительность в минутах; значение — конкретный спектакль.
// Контейнер разрешает несколько спектаклей с одинаковой длительностью.
using DurationIndex = std::multimap<int, PerformancePtr>;

// КОНТЕЙНЕР 4: std::set.
// Хранит уникальные возрастные ограничения в отсортированном порядке.
using AgeRestrictionSet = std::set<int>;

struct SearchCriteria {
    std::string director;
    std::string genre;
    std::optional<int> minimumDuration;
    std::optional<int> maximumDuration;
};

struct Statistics {
    std::size_t total = 0;
    std::size_t balletCount = 0;
    std::size_t operaCount = 0;
    std::size_t musicalCount = 0;
    std::size_t upToTwoHoursCount = 0;
    std::size_t longPerformancesCount = 0;
    long long totalDuration = 0;
    double averageDuration = 0.0;
    PerformancePtr shortest;
    PerformancePtr longest;
    AgeRestrictionSet ageRestrictions;
};

[[nodiscard]] PerformanceVector makeSnapshot(const Catalog& catalog);
[[nodiscard]] TitleIndex buildTitleIndex(const Catalog& catalog);
[[nodiscard]] GenreGroups groupByGenre(const Catalog& catalog);
[[nodiscard]] DurationIndex buildDurationIndex(const Catalog& catalog);
[[nodiscard]] AgeRestrictionSet collectAgeRestrictions(const Catalog& catalog);

[[nodiscard]] PerformanceVector findByTitle(
    const TitleIndex& index,
    std::string_view title
);

[[nodiscard]] PerformanceVector findByGenre(
    const GenreGroups& groups,
    std::string_view genre
);

[[nodiscard]] PerformanceVector findByDuration(
    const DurationIndex& index,
    int duration
);

[[nodiscard]] PerformanceVector findByCriteria(
    const Catalog& catalog,
    const SearchCriteria& criteria
);

void sortByDuration(Catalog& catalog, bool ascending);
void sortByTitle(Catalog& catalog);
void sortByAgeRestriction(Catalog& catalog);

[[nodiscard]] Statistics calculateStatistics(const Catalog& catalog);

} // namespace PerformanceSTL

#endif

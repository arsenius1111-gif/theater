#ifndef THEATER_PERFORMANCE_STL_H
#define THEATER_PERFORMANCE_STL_H

#include "Collection.h"
#include "Performance.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace PerformanceSTL {

using PerformancePtr = std::shared_ptr<Performance>;
using Catalog = Collection<PerformancePtr>;
using PerformanceVector = std::vector<PerformancePtr>;

// Ключ — точное название спектакля; значение — все объекты с таким названием.
// Вектор в значении позволяет корректно обрабатывать повторяющиеся названия.
using TitleIndex = std::unordered_map<std::string, PerformanceVector>;

// Ключ — жанр; значение — все спектакли этого жанра.
// std::map хранит ключи в отсортированном порядке.
using GenreGroups = std::map<std::string, PerformanceVector>;

// Ключ — длительность в минутах; значение — конкретный спектакль.
// std::multimap допускает одинаковые ключи для разных спектаклей.
using DurationIndex = std::multimap<int, PerformancePtr>;

// Множество уникальных возрастных ограничений, отсортированных по возрастанию.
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
    const std::string& title
);

[[nodiscard]] PerformanceVector findByGenre(
    const GenreGroups& groups,
    const std::string& genre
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

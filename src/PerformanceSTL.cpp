#include "PerformanceSTL.h"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <utility>

namespace PerformanceSTL {

namespace {

bool matchesCriteria(
    const PerformancePtr& performance,
    const SearchCriteria& criteria
) {
    if (!performance) {
        return false;
    }

    if (!criteria.director.empty()) {
        // std::ranges::search выполняет поиск подстроки в C++20.
        // Это сохраняет поиск части имени без перехода проекта на C++23.
        const std::string director = performance->getDirector();
        const auto directorMatch = std::ranges::search(
            director,
            criteria.director
        );
        if (directorMatch.begin() == directorMatch.end()) {
            return false;
        }
    }

    if (!criteria.genre.empty() &&
        performance->getGenre() != criteria.genre) {
        return false;
    }

    if (criteria.minimumDuration.has_value() &&
        performance->getDuration() < *criteria.minimumDuration) {
        return false;
    }

    if (criteria.maximumDuration.has_value() &&
        performance->getDuration() > *criteria.maximumDuration) {
        return false;
    }

    return true;
}

} // namespace

PerformanceVector makeSnapshot(const Catalog& catalog) {
    PerformanceVector snapshot;
    snapshot.reserve(catalog.size());
    std::ranges::copy(catalog, std::back_inserter(snapshot));
    return snapshot;
}

TitleIndex buildTitleIndex(const Catalog& catalog) {
    // Реальный экземпляр std::unordered_map создаётся здесь.
    TitleIndex titleIndex;
    titleIndex.reserve(catalog.size());

    for (const auto& performance : catalog) {
        if (performance) {
            titleIndex[performance->getTitle()].push_back(performance);
        }
    }

    return titleIndex;
}

GenreGroups groupByGenre(const Catalog& catalog) {
    // Реальный экземпляр std::map создаётся и заполняется здесь.
    GenreGroups genreGroups;

    for (const auto& performance : catalog) {
        if (performance) {
            genreGroups[performance->getGenre()].push_back(performance);
        }
    }

    return genreGroups;
}

DurationIndex buildDurationIndex(const Catalog& catalog) {
    // Реальный экземпляр std::multimap создаётся и заполняется здесь.
    DurationIndex durationIndex;

    for (const auto& performance : catalog) {
        if (performance) {
            durationIndex.emplace(performance->getDuration(), performance);
        }
    }

    return durationIndex;
}

AgeRestrictionSet collectAgeRestrictions(const Catalog& catalog) {
    // Реальный экземпляр std::set собирает уникальные возрастные значения.
    AgeRestrictionSet ageRestrictions;

    for (const auto& performance : catalog) {
        if (performance) {
            ageRestrictions.insert(performance->getAgeRestriction());
        }
    }

    return ageRestrictions;
}

PerformanceVector findByTitle(
    const TitleIndex& index,
    std::string_view title
) {
    // Heterogeneous lookup: поиск по string_view без создания std::string.
    const auto position = index.find(title);
    return position == index.end() ? PerformanceVector{} : position->second;
}

PerformanceVector findByGenre(
    const GenreGroups& groups,
    std::string_view genre
) {
    const auto position = groups.find(genre);
    return position == groups.end() ? PerformanceVector{} : position->second;
}

PerformanceVector findByDuration(
    const DurationIndex& index,
    int duration
) {
    PerformanceVector result;
    const auto [first, last] = index.equal_range(duration);

    for (auto position = first; position != last; ++position) {
        result.push_back(position->second);
    }

    return result;
}

PerformanceVector findByCriteria(
    const Catalog& catalog,
    const SearchCriteria& criteria
) {
    const auto snapshot = makeSnapshot(catalog);
    const auto matches = [&criteria](const PerformancePtr& performance) {
        return matchesCriteria(performance, criteria);
    };

    PerformanceVector result;
    const auto firstMatch = std::ranges::find_if(snapshot, matches);

    if (firstMatch == snapshot.end()) {
        return result;
    }

    result.push_back(*firstMatch);
    const auto remaining = std::ranges::subrange(
        std::next(firstMatch),
        snapshot.end()
    );
    std::ranges::copy_if(remaining, std::back_inserter(result), matches);

    return result;
}

void sortByDuration(Catalog& catalog, bool ascending) {
    std::ranges::sort(
        catalog,
        [ascending](const PerformancePtr& left, const PerformancePtr& right) {
            if (!left) {
                return static_cast<bool>(right);
            }
            if (!right) {
                return false;
            }

            return ascending
                ? left->getDuration() < right->getDuration()
                : left->getDuration() > right->getDuration();
        }
    );
}

void sortByTitle(Catalog& catalog) {
    std::ranges::sort(
        catalog,
        [](const PerformancePtr& left, const PerformancePtr& right) {
            if (!left) {
                return static_cast<bool>(right);
            }
            if (!right) {
                return false;
            }
            return left->getTitle() < right->getTitle();
        }
    );
}

void sortByAgeRestriction(Catalog& catalog) {
    std::ranges::sort(
        catalog,
        [](const PerformancePtr& left, const PerformancePtr& right) {
            if (!left) {
                return static_cast<bool>(right);
            }
            if (!right) {
                return false;
            }
            return left->getAgeRestriction() < right->getAgeRestriction();
        }
    );
}

Statistics calculateStatistics(const Catalog& catalog) {
    const auto snapshot = makeSnapshot(catalog);
    Statistics statistics;

    statistics.total = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return static_cast<bool>(performance);
        }
    ));

    statistics.balletCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Балет";
        }
    ));

    statistics.operaCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Опера";
        }
    ));

    statistics.musicalCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Мюзикл";
        }
    ));

    statistics.upToTwoHoursCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return performance && performance->getDuration() <= 120;
        }
    ));

    statistics.longPerformancesCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot,
        [](const PerformancePtr& performance) {
            return performance && performance->getDuration() >= 150;
        }
    ));

    std::ranges::for_each(
        snapshot,
        [&statistics](const PerformancePtr& performance) {
            if (performance) {
                statistics.totalDuration += performance->getDuration();
            }
        }
    );

    statistics.ageRestrictions = collectAgeRestrictions(catalog);

    if (statistics.total > 0) {
        statistics.averageDuration =
            static_cast<double>(statistics.totalDuration) /
            static_cast<double>(statistics.total);

        const auto shortest = std::ranges::min_element(
            snapshot,
            [](const PerformancePtr& left, const PerformancePtr& right) {
                if (!left) {
                    return false;
                }
                if (!right) {
                    return true;
                }
                return left->getDuration() < right->getDuration();
            }
        );

        const auto longest = std::ranges::max_element(
            snapshot,
            [](const PerformancePtr& left, const PerformancePtr& right) {
                if (!left) {
                    return static_cast<bool>(right);
                }
                if (!right) {
                    return false;
                }
                return left->getDuration() < right->getDuration();
            }
        );

        if (shortest != snapshot.end()) {
            statistics.shortest = *shortest;
        }
        if (longest != snapshot.end()) {
            statistics.longest = *longest;
        }
    }

    return statistics;
}

} // namespace PerformanceSTL

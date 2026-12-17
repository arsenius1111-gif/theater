#include "PerformanceSTL.h"

#include <algorithm>
#include <iterator>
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

    if (!criteria.director.empty() &&
        performance->getDirector().find(criteria.director) == std::string::npos) {
        return false;
    }

    if (!criteria.genre.empty() &&
        performance->getGenre() != criteria.genre) {
        return false;
    }

    if (criteria.minimumDuration &&
        performance->getDuration() < *criteria.minimumDuration) {
        return false;
    }

    if (criteria.maximumDuration &&
        performance->getDuration() > *criteria.maximumDuration) {
        return false;
    }

    return true;
}

} // namespace

PerformanceVector makeSnapshot(const Catalog& catalog) {
    PerformanceVector snapshot;
    snapshot.reserve(catalog.size());
    std::copy(catalog.begin(), catalog.end(), std::back_inserter(snapshot));
    return snapshot;
}

TitleIndex buildTitleIndex(const Catalog& catalog) {
    TitleIndex index;
    index.reserve(catalog.size());

    const auto snapshot = makeSnapshot(catalog);
    for (const auto& performance : snapshot) {
        if (performance) {
            index[performance->getTitle()].push_back(performance);
        }
    }

    return index;
}

GenreGroups groupByGenre(const Catalog& catalog) {
    GenreGroups groups;

    const auto snapshot = makeSnapshot(catalog);
    for (const auto& performance : snapshot) {
        if (performance) {
            groups[performance->getGenre()].push_back(performance);
        }
    }

    return groups;
}

DurationIndex buildDurationIndex(const Catalog& catalog) {
    DurationIndex index;

    const auto snapshot = makeSnapshot(catalog);
    for (const auto& performance : snapshot) {
        if (performance) {
            index.emplace(performance->getDuration(), performance);
        }
    }

    return index;
}

AgeRestrictionSet collectAgeRestrictions(const Catalog& catalog) {
    AgeRestrictionSet restrictions;

    const auto snapshot = makeSnapshot(catalog);
    for (const auto& performance : snapshot) {
        if (performance) {
            restrictions.insert(performance->getAgeRestriction());
        }
    }

    return restrictions;
}

PerformanceVector findByTitle(
    const TitleIndex& index,
    const std::string& title
) {
    const auto position = index.find(title);
    return position == index.end() ? PerformanceVector{} : position->second;
}

PerformanceVector findByGenre(
    const GenreGroups& groups,
    const std::string& genre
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
    const auto firstMatch = std::find_if(
        snapshot.begin(), snapshot.end(), matches
    );

    if (firstMatch == snapshot.end()) {
        return result;
    }

    result.push_back(*firstMatch);
    std::copy_if(
        std::next(firstMatch),
        snapshot.end(),
        std::back_inserter(result),
        matches
    );

    return result;
}

void sortByDuration(Catalog& catalog, bool ascending) {
    std::sort(
        catalog.begin(),
        catalog.end(),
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
    std::sort(
        catalog.begin(),
        catalog.end(),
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
    std::sort(
        catalog.begin(),
        catalog.end(),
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

    statistics.total = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return static_cast<bool>(performance);
        }
    ));

    statistics.balletCount = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Балет";
        }
    ));

    statistics.operaCount = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Опера";
        }
    ));

    statistics.musicalCount = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return performance && performance->getType() == "Мюзикл";
        }
    ));

    statistics.upToTwoHoursCount = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return performance && performance->getDuration() <= 120;
        }
    ));

    statistics.longPerformancesCount = static_cast<std::size_t>(std::count_if(
        snapshot.begin(), snapshot.end(),
        [](const PerformancePtr& performance) {
            return performance && performance->getDuration() >= 150;
        }
    ));

    std::for_each(
        snapshot.begin(), snapshot.end(),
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

        const auto shortest = std::min_element(
            snapshot.begin(), snapshot.end(),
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

        const auto longest = std::max_element(
            snapshot.begin(), snapshot.end(),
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

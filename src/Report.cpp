#include "../include/Report.h"

#include "../include/Logger.h"
#include "../include/PerformanceTraits.h"

#include <algorithm>
#include <iomanip>
#include <map>
#include <ostream>
#include <sstream>
#include <vector>

namespace Report {

namespace {

using PerformancePtr = std::shared_ptr<Performance>;
using Catalog = Collection<PerformancePtr>;

const std::string heavyLine(60, '=');
const std::string thinLine(60, '-');

void writeSectionTitle(std::ostream& out, int number, const std::string& title) {
    out << '\n' << heavyLine << '\n'
        << number << ". " << title << '\n'
        << heavyLine << '\n';
}

double percent(int part, int whole) {
    return whole > 0 ? static_cast<double>(part) / whole * 100.0 : 0.0;
}

std::vector<const Hall*> hallsSortedByNumber(const Collection<Hall>& halls) {
    std::vector<const Hall*> sorted;

    for (const Hall& hall : halls) {
        sorted.push_back(&hall);
    }

    std::sort(sorted.begin(), sorted.end(),
        [](const Hall* a, const Hall* b) {
            return a->getNumber() < b->getNumber();
        });

    return sorted;
}

int totalRepertoireMinutes(const Hall& hall) {
    int total = 0;

    for (const auto& performance : hall.getPerformances()) {
        if (performance) {
            total += performance->getDuration();
        }
    }

    return total;
}

void writeSummary(
    std::ostream& out,
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    int capacity = 0;
    int sold = 0;

    for (const Hall& hall : halls) {
        capacity += hall.getCapacity();
        sold += hall.getTicketsSold();
    }

    std::map<std::string, int> byType;
    int catalogMinutes = 0;

    for (const auto& performance : catalog) {
        if (performance) {
            ++byType[performance->getType()];
            catalogMinutes += performance->getDuration();
        }
    }

    writeSectionTitle(out, 1, "ОБЩАЯ СВОДКА");

    out << "Количество залов: " << halls.size() << '\n'
        << "Общая вместимость: " << capacity << '\n'
        << "Продано билетов: " << sold << '\n'
        << "Свободных мест: " << capacity - sold << '\n'
        << "Заполняемость: " << std::fixed << std::setprecision(1)
        << percent(sold, capacity) << "%\n"
        << "Количество спектаклей в каталоге: " << catalog.size() << '\n'
        << "Суммарная длительность каталога: "
        << catalogMinutes << " мин.\n";

    for (const auto& [type, count] : byType) {
        out << "  " << type << ": " << count << '\n';
    }
}

void writePerformanceBlock(
    std::ostream& out,
    std::size_t id,
    const Performance& performance
) {
    out << '\n' << "[ID " << id << "] " << performance.getTitle() << '\n'
        << "  Тип: " << performance.getType() << '\n'
        << "  Режиссёр: " << performance.getDirector() << '\n'
        << "  Жанр: " << performance.getGenre() << '\n'
        << "  Длительность: " << performance.getDuration() << " мин.\n"
        << "  Возрастное ограничение: "
        << performance.getAgeRestriction() << "+\n"
        << "  " << PerformanceTraits::specialDescription(performance)
        << '\n';
}

void writeCatalogSection(std::ostream& out, const Catalog& catalog) {
    writeSectionTitle(out, 2, "КАТАЛОГ СПЕКТАКЛЕЙ");

    if (catalog.empty()) {
        out << "Каталог пуст.\n";
        return;
    }

    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (catalog[i]) {
            writePerformanceBlock(out, i, *catalog[i]);
        }
    }
}

void writeHallBlock(std::ostream& out, const Hall& hall) {
    out << '\n' << "Зал №" << hall.getNumber() << '\n'
        << "  Вместимость: " << hall.getCapacity() << '\n'
        << "  Продано билетов: " << hall.getTicketsSold() << '\n'
        << "  Свободных мест: "
        << hall.getCapacity() - hall.getTicketsSold() << '\n'
        << "  Заполняемость: " << std::fixed << std::setprecision(1)
        << percent(hall.getTicketsSold(), hall.getCapacity()) << "%\n"
        << "  Длительность репертуара: "
        << totalRepertoireMinutes(hall) << " мин.\n"
        << "  Репертуар (" << hall.getPerformances().size() << "):\n";

    if (hall.getPerformances().empty()) {
        out << "    — пуст —\n";
        return;
    }

    int position = 1;

    for (const auto& performance : hall.getPerformances()) {
        if (performance) {
            out << "    " << position++ << ") " << performance->getTitle()
                << " (" << performance->getType() << ", "
                << performance->getDuration() << " мин.)\n";
        }
    }
}

void writeHallsSection(std::ostream& out, const Collection<Hall>& halls) {
    writeSectionTitle(out, 3, "ЗАЛЫ");

    if (halls.empty()) {
        out << "Залов нет.\n";
        return;
    }

    for (const Hall* hall : hallsSortedByNumber(halls)) {
        writeHallBlock(out, *hall);
    }
}

std::vector<int> hallNumbersShowing(
    const Collection<Hall>& halls,
    const Performance* performance
) {
    std::vector<int> numbers;

    for (const Hall* hall : hallsSortedByNumber(halls)) {
        for (const auto& linked : hall->getPerformances()) {
            if (linked.get() == performance) {
                numbers.push_back(hall->getNumber());
                break;
            }
        }
    }

    return numbers;
}

void writeDistributionSection(
    std::ostream& out,
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    writeSectionTitle(out, 4, "РАСПРЕДЕЛЕНИЕ СПЕКТАКЛЕЙ ПО ЗАЛАМ");

    if (catalog.empty()) {
        out << "Каталог пуст.\n";
        return;
    }

    int unassigned = 0;

    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (!catalog[i]) {
            continue;
        }

        const auto numbers = hallNumbersShowing(halls, catalog[i].get());

        out << "[ID " << i << "] " << catalog[i]->getTitle() << " -> ";

        if (numbers.empty()) {
            out << "не назначен ни в один зал\n";
            ++unassigned;
            continue;
        }

        out << "залы: ";

        for (std::size_t j = 0; j < numbers.size(); ++j) {
            out << (j == 0 ? "" : ", ") << "№" << numbers[j];
        }

        out << '\n';
    }

    out << thinLine << '\n'
        << "Спектаклей без зала: " << unassigned << '\n';
}

}

std::string build(
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    std::ostringstream out;

    out << heavyLine << '\n'
        << "ОТЧЁТ ИНФОРМАЦИОННОЙ СИСТЕМЫ ТЕАТРА\n"
        << "Дата формирования: " << Logger::timestamp() << '\n'
        << heavyLine << '\n';

    writeSummary(out, halls, catalog);
    writeCatalogSection(out, catalog);
    writeHallsSection(out, halls);
    writeDistributionSection(out, halls, catalog);

    out << '\n' << heavyLine << '\n' << "КОНЕЦ ОТЧЁТА\n";

    return out.str();
}

}
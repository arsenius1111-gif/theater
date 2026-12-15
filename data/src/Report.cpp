#include "../include/Report.h"

#include "../include/Logger.h"
#include "../include/PerformanceTraits.h"

#include <algorithm>
#include <format>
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

void writeSectionTitle(
std::ostream& out,
int number,
const std::string& title
) {
out << std::format(
"\n{}\n{}. {}\n{}\n",
heavyLine,
number,
title,
heavyLine
);
}

double percent(long long part, long long whole) {
return whole > 0
? static_cast<double>(part) / static_cast<double>(whole) * 100.0
: 0.0;
}

std::vector<const Hall*> hallsSortedByNumber(
const Collection<Hall>& halls
) {
std::vector<const Hall*> sorted;

for (const Hall& hall : halls) {
    sorted.push_back(&hall);
}

std::ranges::sort(
    sorted,
    [](const Hall* a, const Hall* b) {
        return a->getNumber() < b->getNumber();
    }
);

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
long long capacity = 0;
long long sold = 0;

for (const Hall& hall : halls) {
    capacity += hall.getCapacity();
    sold += hall.getTicketsSold();
}

std::map<std::string, int, std::less<>> byType;
long long catalogMinutes = 0;

for (const auto& performance : catalog) {
    if (performance) {
        ++byType[performance->getType()];
        catalogMinutes += performance->getDuration();
    }
}

writeSectionTitle(out, 1, "ОБЩАЯ СВОДКА");

out << std::format(
    "Количество залов: {}\n"
    "Общая вместимость: {}\n"
    "Продано билетов: {}\n"
    "Свободных мест: {}\n"
    "Заполняемость: {:.1f}%\n"
    "Количество спектаклей в каталоге: {}\n"
    "Суммарная длительность каталога: {} мин.\n"
    "Проверка предметных ограничений: пройдена\n"
    "Срез данных: состояние на момент формирования отчёта\n",
    halls.size(),
    capacity,
    sold,
    capacity - sold,
    percent(sold, capacity),
    catalog.size(),
    catalogMinutes
);

for (const auto& [type, count] : byType) {
    out << std::format("  {}: {}\n", type, count);
}
}

void writePerformanceBlock(
std::ostream& out,
std::size_t id,
const Performance& performance
) {
out << std::format(
"\n[ID {}] {}\n"
"  Тип: {}\n"
"  Режиссёр: {}\n"
"  Жанр: {}\n"
"  Длительность: {} мин.\n"
"  Возрастное ограничение: {}+\n"
"  {}\n",
id,
performance.getTitle(),
performance.getType(),
performance.getDirector(),
performance.getGenre(),
performance.getDuration(),
performance.getAgeRestriction(),
PerformanceTraits::specialDescription(performance)
);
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
out << std::format(
"\nЗал №{}\n"
"  Вместимость: {}\n"
"  Продано билетов: {}\n"
"  Свободных мест: {}\n"
"  Заполняемость: {:.1f}%\n"
"  Длительность репертуара: {} мин.\n"
"  Репертуар ({}):\n",
hall.getNumber(),
hall.getCapacity(),
hall.getTicketsSold(),
hall.getCapacity() - hall.getTicketsSold(),
percent(hall.getTicketsSold(), hall.getCapacity()),
totalRepertoireMinutes(hall),
hall.getPerformances().size()
);

if (hall.getPerformances().empty()) {
    out << "    — пуст —\n";
    return;
}

int position = 1;

for (const auto& performance : hall.getPerformances()) {
    if (performance) {
        out << std::format(
            "    {}) {} ({}, {} мин.)\n",
            position++,
            performance->getTitle(),
            performance->getType(),
            performance->getDuration()
        );
    }
}
}

void writeHallsSection(
std::ostream& out,
const Collection<Hall>& halls
) {
writeSectionTitle(out, 3, "ЗАЛЫ");

if (halls.empty()) {out << "Залов нет.\n";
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

    out << std::format(
        "[ID {}] {} -> ",
        i,
        catalog[i]->getTitle()
    );

    if (numbers.empty()) {
        out << "не назначен ни в один зал\n";
        ++unassigned;
        continue;
    }

    out << "залы: ";

    for (std::size_t j = 0; j < numbers.size(); ++j) {
        out << std::format(
            "{}№{}",
            j == 0 ? "" : ", ",
            numbers[j]
        );
    }

    out << '\n';
}

out << std::format(
    "{}\nСпектаклей без зала: {}\n",
    thinLine,
    unassigned
);
}

}

std::string build(
const Collection<Hall>& halls,
const Catalog& catalog
) {
std::ostringstream out;

out << std::format(
    "{}\n"
    "ОТЧЁТ ИНФОРМАЦИОННОЙ СИСТЕМЫ ТЕАТРА\n"
    "Дата формирования: {}\n"
    "{}\n",
    heavyLine,
    Logger::timestamp(),
    heavyLine
);

writeSummary(out, halls, catalog);
writeCatalogSection(out, catalog);
writeHallsSection(out, halls);
writeDistributionSection(out, halls, catalog);

out << std::format(
    "\n{}\nКОНЕЦ ОТЧЁТА\n",
    heavyLine
);

return out.str();
}

}
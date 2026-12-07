#include "../include/StateIO.h"

#include "../include/Ballet.h"
#include "../include/InputValidation.h"
#include "../include/Musical.h"
#include "../include/Opera.h"
#include "../include/PerformanceTraits.h"
#include "../Exceptions/InvalidDataException.h"

#include <iomanip>
#include <istream>
#include <ostream>
#include <set>
#include <string>
#include <vector>

namespace StateIO {

namespace {

struct PerformanceRecord {
    std::size_t id = 0;
    std::string type;
    std::string title;
    std::string director;
    std::string genre;
    int duration = 0;
    int ageRestriction = 0;
    int special = 0;
};

struct HallRecord {
    int number = 0;
    int capacity = 0;
    int ticketsSold = 0;
    std::vector<std::size_t> links;
};

std::size_t findPerformanceId(
    const Catalog& catalog,
    const Performance* target
) {
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (catalog[i].get() == target) {
            return i;
        }
    }

    throw InvalidDataException(
        "Репертуар ссылается на спектакль, отсутствующий в каталоге.");
}

void writePerformance(
    std::ostream& output,
    std::size_t id,
    const Performance& performance
) {
    output << "PERFORMANCE " << id << ' '
           << PerformanceTraits::typeCode(performance) << ' '
           << std::quoted(performance.getTitle()) << ' '
           << std::quoted(performance.getDirector()) << ' '
           << std::quoted(performance.getGenre()) << ' '
           << performance.getDuration() << ' '
           << performance.getAgeRestriction() << ' '
           << PerformanceTraits::specialValue(performance) << '\n';
}

void writeHall(
    std::ostream& output,
    const Hall& hall,
    const Catalog& catalog
) {
    const auto& repertoire = hall.getPerformances();

    output << "HALL " << hall.getNumber() << ' '
           << hall.getCapacity() << ' '
           << hall.getTicketsSold() << ' '
           << repertoire.size();

    for (const auto& linked : repertoire) {
        if (!linked) {
            throw InvalidDataException(
                "Репертуар зала содержит пустой указатель.");
        }

        output << ' ' << findPerformanceId(catalog, linked.get());
    }

    output << '\n';
}

void expectKeyword(std::istream& input, const std::string& expected) {
    std::string word;

    if (!(input >> word) || word != expected) {
        throw InvalidDataException(
            "Ожидался маркер «" + expected + "», но он не найден "
            "(файл повреждён или имеет неверную структуру).");
    }
}

std::size_t readCount(std::istream& input, const std::string& what) {
    std::size_t count = 0;

    if (!(input >> count) || count > maxRecords) {
        throw InvalidDataException(
            "Некорректное количество записей: " + what + ".");
    }

    return count;
}

PerformanceRecord readPerformanceRecord(std::istream& input) {
    PerformanceRecord record;

    expectKeyword(input, "PERFORMANCE");

    if (!(input >> record.id
                >> record.type
                >> std::quoted(record.title)
                >> std::quoted(record.director)
                >> std::quoted(record.genre)
                >> record.duration
                >> record.ageRestriction
                >> record.special)) {
        throw InvalidDataException("Ошибка чтения записи спектакля.");
    }

    return record;
}

void validatePerformanceRecord(
    const PerformanceRecord& record,
    std::size_t expectedId
) {
    if (record.id != expectedId) {
        throw InvalidDataException(
            "Некорректный или повторяющийся ID спектакля: "
            + std::to_string(record.id) + ".");
    }

    if (!isValidText(record.title, 150) ||
        !isValidPersonName(record.director) ||
        !isValidText(record.genre, 80) ||
        record.duration <= 0 ||
        record.ageRestriction < 0) {
        throw InvalidDataException(
            "Некорректные характеристики спектакля с ID "
            + std::to_string(record.id) + ".");
    }
}

void validateFlag(int value, const std::string& what) {
    if (value != 0 && value != 1) {
        throw InvalidDataException(
            "Некорректное значение в файле: " + what + ".");
    }
}

PerformancePtr makePerformance(const PerformanceRecord& record) {
    PerformancePtr performance;

    if (record.type == "BALLET") {
        if (record.special <= 0) {
            throw InvalidDataException(
                "Некорректное количество танцоров в файле.");
        }

        performance = std::make_shared<Ballet>(
            record.title, record.director, record.duration,
            record.ageRestriction, record.special);

    } else if (record.type == "OPERA") {
        validateFlag(record.special, "наличие речитативов");

        performance = std::make_shared<Opera>(
            record.title, record.director, record.duration,
            record.ageRestriction, record.special == 1);

    } else if (record.type == "MUSICAL") {
        validateFlag(record.special, "наличие живой группы");

        performance = std::make_shared<Musical>(
            record.title, record.director, record.duration,
            record.ageRestriction, record.special == 1);

    } else {
        throw InvalidDataException(
            "В файле указан неизвестный тип спектакля: "
            + record.type + ".");
    }

    performance->setGenre(record.genre);

    return performance;
}
HallRecord readHallRecord(std::istream& input) {
    HallRecord record;
    std::size_t linkCount = 0;

    expectKeyword(input, "HALL");

    if (!(input >> record.number
                >> record.capacity
                >> record.ticketsSold
                >> linkCount) ||
        linkCount > maxRecords) {
        throw InvalidDataException("Ошибка чтения записи зала.");
    }

    for (std::size_t i = 0; i < linkCount; ++i) {
        std::size_t id = 0;

        if (!(input >> id)) {
            throw InvalidDataException(
                "Ошибка чтения связи зала со спектаклем.");
        }

        record.links.push_back(id);
    }

    return record;
}

void validateHallRecord(const HallRecord& record) {
    if (record.number <= 0 ||
        record.capacity <= 0 ||
        record.ticketsSold < 0 ||
        record.ticketsSold > record.capacity) {
        throw InvalidDataException(
            "Некорректные характеристики зала №"
            + std::to_string(record.number) + ".");
    }
}

Hall makeHall(const HallRecord& record, const Catalog& catalog) {
    Hall hall(record.number, record.capacity);
    hall.restoreTicketsSold(record.ticketsSold);

    int totalDuration = 0;

    for (const std::size_t id : record.links) {
        if (id >= catalog.size()) {
            throw InvalidDataException(
                "Зал №" + std::to_string(record.number)
                + " ссылается на несуществующий спектакль "
                + std::to_string(id) + ".");
        }

        totalDuration += catalog[id]->getDuration();

        if (totalDuration > maxRepertoireMinutes) {
            throw InvalidDataException(
                "Длительность репертуара зала №"
                + std::to_string(record.number)
                + " превышает 480 минут.");
        }

        hall.getPerformances().add(catalog[id]);
    }

    return hall;
}

}

void writeHeader(std::ostream& output) {
    output << "THEATER_STATE " << formatVersion << '\n';
}

void writeCatalog(std::ostream& output, const Catalog& catalog) {
    output << "PERFORMANCES " << catalog.size() << '\n';

    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (!catalog[i]) {
            throw InvalidDataException("Каталог содержит пустой указатель.");
        }

        writePerformance(output, i, *catalog[i]);
    }

    output << "END_PERFORMANCES\n";
}

void writeHalls(
    std::ostream& output,
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    output << "HALLS " << halls.size() << '\n';

    for (const Hall& hall : halls) {
        writeHall(output, hall, catalog);
    }

    output << "END_HALLS\n";
}

void writeFooter(std::ostream& output) {
    output << "END_STATE\n";
}


void readHeader(std::istream& input) {
    std::string signature;
    int version = 0;

    if (!(input >> signature >> version) ||
        signature != "THEATER_STATE") {
        throw InvalidDataException(
            "Неверный заголовок файла состояния.");
    }

    if (version != formatVersion) {
        throw InvalidDataException(
            "Неподдерживаемая версия файла состояния: "
            + std::to_string(version) + ".");
    }
}

Catalog readCatalog(std::istream& input) {
    Catalog catalog;

    expectKeyword(input, "PERFORMANCES");
    const std::size_t count = readCount(input, "спектакли");

    for (std::size_t i = 0; i < count; ++i) {
        const PerformanceRecord record = readPerformanceRecord(input);

        validatePerformanceRecord(record, i);
        catalog.add(makePerformance(record));
    }

    expectKeyword(input, "END_PERFORMANCES");

    return catalog;
}

Collection<Hall> readHalls(std::istream& input, const Catalog& catalog) {
    Collection<Hall> halls;
    std::set<int> usedNumbers;

    expectKeyword(input, "HALLS");
    const std::size_t count = readCount(input, "залы");

    for (std::size_t i = 0; i < count; ++i) {
        const HallRecord record = readHallRecord(input);

        validateHallRecord(record);

        if (!usedNumbers.insert(record.number).second) {
            throw InvalidDataException(
                "Повторяющийся номер зала: "
                + std::to_string(record.number) + ".");
        }

        halls.add(makeHall(record, catalog));
    }

    expectKeyword(input, "END_HALLS");

    return halls;
}

void readFooter(std::istream& input) {
    expectKeyword(input, "END_STATE");

    input >> std::ws;

    if (!input.eof()) {
        throw InvalidDataException(
            "После маркера конца данных обнаружены лишние символы.");
    }
}

}
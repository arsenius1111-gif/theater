#include "../include/StateIO.h"

#include "../include/Ballet.h"
#include "../include/Musical.h"
#include "../include/Opera.h"
#include "../include/PerformanceTraits.h"
#include "../include/DomainRules.h"
#include "../include/TextValidation.h"

#include "../Exceptions/InvalidDataException.h"

#include <array>
#include <charconv>
#include <cstddef>
#include <format>
#include <iomanip>
#include <istream>
#include <memory>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace StateIO {

namespace {

constexpr std::size_t maxLineLength = 4096;
constexpr std::array<unsigned char, 3> utf8BomBytes{0xEFU, 0xBBU, 0xBFU};

[[nodiscard]] bool startsWithUtf8Bom(const std::string& value) noexcept {
    if (value.size() < utf8BomBytes.size()) {
        return false;
    }

    for (std::size_t index = 0; index < utf8BomBytes.size(); ++index) {
        if (static_cast<unsigned char>(value[index]) != utf8BomBytes[index]) {
            return false;
        }
    }

    return true;
}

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


std::string readRequiredLine(
    std::istream& input,
    std::string_view description,
    bool allowUtf8Bom = false
) {
    std::string line;
    char character = '\0';

    while (input.get(character)) {
        if (character == '\n') {
            break;
        }

        if (line.size() >= maxLineLength) {
            throw InvalidDataException(
                std::format(
                    "Строка «{}» превышает допустимую длину {} символов.",
                    description,
                    maxLineLength
                )
            );
        }

        line.push_back(character);
    }

    if (input.bad()) {
        throw std::ios_base::failure("Ошибка чтения файла состояния.");
    }

    if (line.empty() && input.eof()) {
        throw InvalidDataException(
            std::format(
                "Неожиданный конец файла при чтении: {}.",
                description
            )
        );
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    if (allowUtf8Bom && startsWithUtf8Bom(line)) {
        line.erase(0, utf8BomBytes.size());
    }

    if (line.empty()) {
        throw InvalidDataException(
            std::format(
                "Обнаружена пустая строка вместо записи: {}.",
                description
            )
        );
    }

    if (!TextValidation::isValidUtf8(line)) {
        throw InvalidDataException(
            std::format(
                "Строка «{}» содержит некорректный UTF-8, управляющие "
                "или невидимые символы.",
                description
            )
        );
    }

    return line;
}

template <typename ParsedValue, typename Parser>
void parseExactLine(
    const std::string& line,
    std::string_view description,
    ParsedValue& parsedValue,
    Parser&& parser
) {
    std::istringstream input(line);
    std::forward<Parser>(parser)(input, parsedValue);
    input >> std::ws;

    if (input.peek() != std::char_traits<char>::eof()) {
        throw InvalidDataException(
            std::format(
                "В записи «{}» обнаружены лишние или неизвестные данные.",
                description
            )
        );
    }
}

template <typename Integer>
Integer readIntegerToken(
    std::istream& input,
    std::string_view description
) {
    std::string token;

    if (!(input >> token)) {
        throw InvalidDataException(
            std::format(
                "Отсутствует числовое значение: {}.",
                description
            )
        );
    }

    Integer value{};
    if (const auto conversion = std::from_chars(
            token.data(),
            token.data() + token.size(),
            value
        ); conversion.ec != std::errc{} ||
           conversion.ptr != token.data() + token.size()) {
        throw InvalidDataException(
            std::format(
                "Некорректное числовое значение «{}» в поле {}.",
                token,
                description
            )
        );
    }

    return value;
}

std::string readQuotedString(
    std::istream& input,
    std::string_view description
) {
    input >> std::ws;

    if (char delimiter = '\0'; !input.get(delimiter) || delimiter != '"') {
        throw InvalidDataException(
            std::format(
                "Поле {} должно быть записано в кавычках.",
                description
            )
        );
    }

    std::string value;
    char character = '\0';
    bool closed = false;

    while (input.get(character)) {
        if (character == '"') {
            closed = true;
            break;
        }

        if (character == '\\') {
            char escaped = '\0';
            if (!input.get(escaped) || (escaped != '\\' && escaped != '"')) {
                throw InvalidDataException(
                    std::format(
                        "Недопустимая escape-последовательность в поле {}. "
                        "Разрешено экранировать только кавычку и обратную косую черту.",
                        description
                    )
                );
            }
            value.push_back(escaped);
            continue;
        }

        value.push_back(character);
    }

    if (!closed) {
        throw InvalidDataException(
            std::format(
                "Текстовое поле {} не закрыто кавычками.",
                description
            )
        );
    }

    if (!TextValidation::isValidUtf8(value)) {
        throw InvalidDataException(
            std::format(
                "Текстовое поле {} содержит некорректные символы.",
                description
            )
        );
    }

    return value;
}

void expectExactLine(
    std::istream& input,
    std::string_view expected,
    std::string_view description
) {
    const std::string line = readRequiredLine(input, description);

    if (line != expected) {
        throw InvalidDataException(
            std::format(
                "Ожидалась запись «{}», обнаружено «{}».",
                expected,
                line
            )
        );
    }
}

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
        "Репертуар ссылается на спектакль, отсутствующий в каталоге."
    );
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

    output << "HALL "
           << hall.getNumber() << ' '
           << hall.getCapacity() << ' '
           << hall.getTicketsSold() << ' '
           << repertoire.size();

    for (const auto& linked : repertoire) {
        if (!linked) {
            throw InvalidDataException(
                "Репертуар зала содержит пустой указатель."
            );
        }

        output << ' ' << findPerformanceId(catalog, linked.get());
    }

    output << '\n';
}

void validatePerformanceRecord(
    const PerformanceRecord& record,
    std::size_t expectedId
) {
    if (record.id != expectedId) {
        throw InvalidDataException(
            std::format(
                "Некорректный или повторяющийся ID спектакля: {}.",
                record.id
            )
        );
    }

    if (!TextValidation::isValidText(record.title, 150)) {
        throw InvalidDataException(
            std::format(
                "Название спектакля с ID {} содержит недопустимые символы.",
                record.id
            )
        );
    }

    if (!TextValidation::isValidPersonName(record.director)) {
        throw InvalidDataException(
            std::format(
                "Имя режиссёра в записи спектакля с ID {} содержит "
                "недопустимые символы.",
                record.id
            )
        );
    }

    if (!TextValidation::isValidText(record.genre, 80)) {
        throw InvalidDataException(
            std::format(
                "Жанр спектакля с ID {} содержит недопустимые символы.",
                record.id
            )
        );
    }

    if (record.duration <= 0 || record.ageRestriction < 0) {
        throw InvalidDataException(
            std::format(
                "Некорректная длительность или возрастное ограничение "
                "спектакля с ID {}.",
                record.id
            )
        );
    }
}

void validateFlag(int value, std::string_view description) {
    if (value != 0 && value != 1) {
        throw InvalidDataException(
            std::format(
                "Некорректное значение в файле: {}. Допустимы только 0 или 1.",
                description
            )
        );
    }
}

PerformancePtr makePerformance(const PerformanceRecord& record) {
    PerformancePtr performance;

    if (record.type == "BALLET") {
        if (record.special <= 0) {
            throw InvalidDataException(
                "Количество танцоров в записи балета должно быть положительным."
            );
        }

        performance = std::make_shared<Ballet>(
            record.title,
            record.director,
            record.duration,
            record.ageRestriction,
            record.special
        );
    } else if (record.type == "OPERA") {
        validateFlag(record.special, "наличие речитативов");

        performance = std::make_shared<Opera>(
            record.title,
            record.director,
            record.duration,
            record.ageRestriction,
            record.special == 1
        );
    } else if (record.type == "MUSICAL") {
        validateFlag(record.special, "наличие живой группы");

        performance = std::make_shared<Musical>(
            record.title,
            record.director,
            record.duration,
            record.ageRestriction,
            record.special == 1
        );
    } else {
        throw InvalidDataException(
            std::format(
                "В файле указан неизвестный тип спектакля: {}.",
                record.type
            )
        );
    }

    performance->setGenre(record.genre);
    return performance;
}

void parsePerformanceRecordLine(
    std::istream& lineInput,
    PerformanceRecord& record
) {
    if (std::string keyword; !(lineInput >> keyword) || keyword != "PERFORMANCE") {
        throw InvalidDataException("Ожидалась запись PERFORMANCE.");
    }

    record.id = readIntegerToken<std::size_t>(lineInput, "ID спектакля");
    if (!(lineInput >> record.type)) {
        throw InvalidDataException("Отсутствует тип спектакля.");
    }

    record.title = readQuotedString(lineInput, "название спектакля");
    record.director = readQuotedString(lineInput, "режиссёр");
    record.genre = readQuotedString(lineInput, "жанр");
    record.duration = readIntegerToken<int>(lineInput, "длительность");
    record.ageRestriction = readIntegerToken<int>(
        lineInput,
        "возрастное ограничение"
    );
    record.special = readIntegerToken<int>(
        lineInput,
        "специальная характеристика спектакля"
    );
}

PerformanceRecord readPerformanceRecord(
    std::istream& input,
    std::size_t recordNumber
) {
    PerformanceRecord record;
    const std::string description = std::format("спектакль №{}", recordNumber + 1);
    const std::string line = readRequiredLine(input, description);
    parseExactLine(line, description, record, parsePerformanceRecordLine);
    return record;
}

void parseHallRecordLine(std::istream& lineInput, HallRecord& record) {
    if (std::string keyword; !(lineInput >> keyword) || keyword != "HALL") {
        throw InvalidDataException("Ожидалась запись HALL.");
    }

    record.number = readIntegerToken<int>(lineInput, "номер зала");
    record.capacity = readIntegerToken<int>(lineInput, "вместимость зала");
    record.ticketsSold = readIntegerToken<int>(
        lineInput,
        "количество проданных билетов"
    );

    const std::size_t linkCount = readIntegerToken<std::size_t>(
        lineInput,
        "количество спектаклей в репертуаре"
    );
    if (linkCount > maxRecords) {
        throw InvalidDataException(
            "Количество спектаклей в репертуаре превышает допустимый предел."
        );
    }

    record.links.reserve(linkCount);
    for (std::size_t i = 0; i < linkCount; ++i) {
        record.links.push_back(
            readIntegerToken<std::size_t>(
                lineInput,
                "ID спектакля в репертуаре"
            )
        );
    }
}

HallRecord readHallRecord(
    std::istream& input,
    std::size_t recordNumber
) {
    HallRecord record;
    const std::string description = std::format("зал №{}", recordNumber + 1);
    const std::string line = readRequiredLine(input, description);
    parseExactLine(line, description, record, parseHallRecordLine);
    return record;
}

void validateHallRecord(const HallRecord& record) {
    if (record.number <= 0 ||
        record.capacity <= 0 ||
        record.ticketsSold < 0 ||
        record.ticketsSold > record.capacity) {
        throw InvalidDataException(
            std::format(
                "Некорректные характеристики зала №{}.",
                record.number
            )
        );
    }
}

Hall makeHall(const HallRecord& record, const Catalog& catalog) {
    Hall hall(record.number, record.capacity);
    hall.restoreTicketsSold(record.ticketsSold);

    int totalDuration = 0;

    for (const std::size_t id : record.links) {
        if (id >= catalog.size()) {
            throw InvalidDataException(
                std::format(
                    "Зал №{} ссылается на несуществующий спектакль {}.",
                    record.number,
                    id
                )
            );
        }

        const int performanceDuration = catalog[id]->getDuration();
        if (!DomainRules::canAddRepertoireDuration(totalDuration, performanceDuration)) {
            throw InvalidDataException(
                std::format(
                    "Длительность репертуара зала №{} превышает {} минут.",
                    record.number,
                    DomainRules::maxRepertoireMinutes
                )
            );
        }

        totalDuration += performanceDuration;
        hall.getPerformances().add(catalog[id]);
    }

    return hall;
}

struct SectionCountRecord {
    std::string_view expectedMarker;
    std::string_view description;
    std::size_t count = 0;
};

void parseSectionCountLine(
    std::istream& lineInput,
    SectionCountRecord& record
) {
    if (std::string marker; !(lineInput >> marker) || marker != record.expectedMarker) {
        throw InvalidDataException(
            std::format(
                "Ожидался маркер секции {}.",
                record.expectedMarker
            )
        );
    }

    record.count = readIntegerToken<std::size_t>(
        lineInput,
        std::format("количество записей: {}", record.description)
    );

    if (record.count > maxRecords) {
        throw InvalidDataException(
            std::format(
                "Количество записей «{}» превышает допустимый предел {}.",
                record.description,
                maxRecords
            )
        );
    }
}

std::size_t readSectionCount(
    std::istream& input,
    std::string_view expectedMarker,
    std::string_view description
) {
    const std::string line = readRequiredLine(input, description);
    SectionCountRecord record{expectedMarker, description, 0};
    parseExactLine(line, description, record, parseSectionCountLine);
    return record.count;
}

struct HeaderRecord {
    int version = 0;
};

void parseHeaderLine(std::istream& lineInput, HeaderRecord& record) {
    if (std::string signature; !(lineInput >> signature) || signature != "THEATER_STATE") {
        throw InvalidDataException(
            "Неверная сигнатура файла состояния. Ожидался THEATER_STATE."
        );
    }

    record.version = readIntegerToken<int>(lineInput, "версия файла");
}

} // namespace

void writeHeader(std::ostream& output) {
    output << "THEATER_STATE " << formatVersion << '\n';
}

void writeCatalog(std::ostream& output, const Catalog& catalog) {
    output << "PERFORMANCES " << catalog.size() << '\n';

    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (!catalog[i]) {
            throw InvalidDataException(
                "Каталог содержит пустой указатель."
            );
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
    const std::string line = readRequiredLine(
        input,
        "заголовок файла",
        true
    );
    HeaderRecord header;
    parseExactLine(line, "заголовок файла", header, parseHeaderLine);

    if (header.version != formatVersion) {
        throw InvalidDataException(
            std::format(
                "Неподдерживаемая версия файла состояния: {}. Ожидается версия {}.",
                header.version,
                formatVersion
            )
        );
    }
}

Catalog readCatalog(std::istream& input) {
    Catalog catalog;
    const std::size_t count = readSectionCount(
        input,
        "PERFORMANCES",
        "спектакли"
    );

    for (std::size_t i = 0; i < count; ++i) {
        const PerformanceRecord record = readPerformanceRecord(input, i);
        validatePerformanceRecord(record, i);
        catalog.add(makePerformance(record));
    }

    expectExactLine(input, "END_PERFORMANCES", "конец секции спектаклей");
    return catalog;
}

Collection<Hall> readHalls(
    std::istream& input,
    const Catalog& catalog
) {
    Collection<Hall> halls;
    std::set<int> usedNumbers;
    std::size_t totalLinks = 0;

    const std::size_t count = readSectionCount(
        input,
        "HALLS",
        "залы"
    );

    for (std::size_t i = 0; i < count; ++i) {
        const HallRecord record = readHallRecord(input, i);
        validateHallRecord(record);

        if (record.links.size() > DomainRules::maxTotalRepertoireLinks - totalLinks) {
            throw InvalidDataException(
                "Общее количество связей залов со спектаклями "
                "превышает допустимый предел."
            );
        }
        totalLinks += record.links.size();

        if (!usedNumbers.insert(record.number).second) {
            throw InvalidDataException(
                std::format(
                    "Повторяющийся номер зала: {}.",
                    record.number
                )
            );
        }

        halls.add(makeHall(record, catalog));
    }

    expectExactLine(input, "END_HALLS", "конец секции залов");
    return halls;
}

void readFooter(std::istream& input) {
    expectExactLine(input, "END_STATE", "конец файла состояния");

    if (input.peek() != std::char_traits<char>::eof()) {
        throw InvalidDataException(
            "После маркера END_STATE обнаружены лишние символы или записи."
        );
    }

    if (input.bad()) {
        throw InvalidDataException(
            "Ошибка чтения файла после маркера END_STATE."
        );
    }
}

} 
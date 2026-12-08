#include "../include/StateIO.h"

#include "../include/Ballet.h"
#include "../include/Musical.h"
#include "../include/Opera.h"
#include "../include/PerformanceTraits.h"

#include "../Exceptions/InvalidDataException.h"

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
#include <vector>

namespace StateIO {

namespace {

constexpr std::size_t maxLineLength = 4096;
constexpr std::size_t maxTotalRepertoireLinks = 100000;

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


bool isForbiddenFileCodePoint(unsigned int codePoint) noexcept {
    return codePoint <= 0x1FU ||
        (codePoint >= 0x7FU && codePoint <= 0x9FU) ||
        codePoint == 0x00ADU ||
        (codePoint >= 0x200BU && codePoint <= 0x200FU) ||
        (codePoint >= 0x202AU && codePoint <= 0x202EU) ||
        codePoint == 0x2028U || codePoint == 0x2029U ||
        (codePoint >= 0x2060U && codePoint <= 0x206FU) ||
        codePoint == 0xFEFFU || codePoint == 0xFFFDU ||
        (codePoint >= 0xFDD0U && codePoint <= 0xFDEFU) ||
        (codePoint & 0xFFFFU) == 0xFFFEU ||
        (codePoint & 0xFFFFU) == 0xFFFFU;
}

bool decodeFileCodePoint(
    std::string_view value,
    std::size_t& index,
    unsigned int& codePoint
) noexcept {
    if (index >= value.size()) {
        return false;
    }

    const auto first = static_cast<unsigned char>(value[index]);
    std::size_t sequenceLength = 0;

    if (first <= 0x7FU) {
        codePoint = first;
        sequenceLength = 1;
    } else if (first >= 0xC2U && first <= 0xDFU) {
        codePoint = first & 0x1FU;
        sequenceLength = 2;
    } else if (first >= 0xE0U && first <= 0xEFU) {
        codePoint = first & 0x0FU;
        sequenceLength = 3;
    } else if (first >= 0xF0U && first <= 0xF4U) {
        codePoint = first & 0x07U;
        sequenceLength = 4;
    } else {
        return false;
    }

    if (index + sequenceLength > value.size()) {
        return false;
    }

    for (std::size_t offset = 1; offset < sequenceLength; ++offset) {
        const auto next = static_cast<unsigned char>(value[index + offset]);
        if ((next & 0xC0U) != 0x80U) {
            return false;
        }

        if (offset == 1) {
            if ((first == 0xE0U && next < 0xA0U) ||
                (first == 0xEDU && next > 0x9FU) ||
                (first == 0xF0U && next < 0x90U) ||
                (first == 0xF4U && next > 0x8FU)) {
                return false;
            }
        }

        codePoint = (codePoint << 6U) | (next & 0x3FU);
    }

    index += sequenceLength;
    return !isForbiddenFileCodePoint(codePoint);
}

bool isValidFileUtf8(std::string_view value) noexcept {
    std::size_t index = 0;
    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeFileCodePoint(value, index, codePoint)) {
            return false;
        }
    }
    return true;
}

bool isFileLetter(unsigned int codePoint) noexcept {
    return (codePoint >= 0x0041U && codePoint <= 0x005AU) ||
        (codePoint >= 0x0061U && codePoint <= 0x007AU) ||
        (codePoint >= 0x00C0U && codePoint <= 0x02AFU &&
            codePoint != 0x00D7U && codePoint != 0x00F7U) ||
        (codePoint >= 0x0370U && codePoint <= 0x03FFU) ||
        (codePoint >= 0x0400U && codePoint <= 0x052FU) ||
        (codePoint >= 0x0531U && codePoint <= 0x0588U) ||
        (codePoint >= 0x05D0U && codePoint <= 0x05EAU) ||
        (codePoint >= 0x0620U && codePoint <= 0x064AU) ||
        (codePoint >= 0x066EU && codePoint <= 0x06D3U) ||
        (codePoint >= 0x0710U && codePoint <= 0x074AU) ||
        (codePoint >= 0x0904U && codePoint <= 0x0939U) ||
        (codePoint >= 0x0E01U && codePoint <= 0x0E2EU) ||
        (codePoint >= 0x1E00U && codePoint <= 0x1EFFU) ||
        (codePoint >= 0x3041U && codePoint <= 0x3096U) ||
        (codePoint >= 0x30A1U && codePoint <= 0x30FAU) ||
        (codePoint >= 0x3400U && codePoint <= 0x4DBFU) ||
        (codePoint >= 0x4E00U && codePoint <= 0x9FFFU) ||
        (codePoint >= 0xAC00U && codePoint <= 0xD7A3U);
}

bool isFileDigit(unsigned int codePoint) noexcept {
    return (codePoint >= 0x0030U && codePoint <= 0x0039U) ||
        (codePoint >= 0x0660U && codePoint <= 0x0669U) ||
        (codePoint >= 0x06F0U && codePoint <= 0x06F9U) ||
        (codePoint >= 0x0966U && codePoint <= 0x096FU);
}

bool isFileCombiningMark(unsigned int codePoint) noexcept {
    return (codePoint >= 0x0300U && codePoint <= 0x036FU) ||
        (codePoint >= 0x0483U && codePoint <= 0x0489U) ||
        (codePoint >= 0x1AB0U && codePoint <= 0x1AFFU) ||
        (codePoint >= 0x1DC0U && codePoint <= 0x1DFFU) ||
        (codePoint >= 0x20D0U && codePoint <= 0x20FFU) ||
        (codePoint >= 0xFE20U && codePoint <= 0xFE2FU);
}

bool isFilePunctuation(unsigned int codePoint) noexcept {
    // Разрешаем только обычную пунктуацию, используемую в названиях.
    // Технические символы вроде @, #, $, `, \, {, }, | и ~ запрещены.
    constexpr std::string_view asciiPunctuation = R"(!&'()+,-./:;?[]_"%)";
    if (codePoint <= 0x7FU) {
        return asciiPunctuation.find(static_cast<char>(codePoint)) !=
            std::string_view::npos;
    }

    return codePoint == 0x00ABU || codePoint == 0x00BBU ||
        codePoint == 0x0589U || codePoint == 0x058AU ||
        (codePoint >= 0x2010U && codePoint <= 0x2015U) ||
        (codePoint >= 0x2018U && codePoint <= 0x201FU) ||
        codePoint == 0x2026U || codePoint == 0x2116U;
}

bool isValidStateText(
    std::string_view value,
    std::size_t maxLength
) noexcept {
    if (value.empty() || value.size() > maxLength || !isValidFileUtf8(value)) {
        return false;
    }

    std::size_t index = 0;
    bool hasLetterOrDigit = false;
    bool previousWasLetter = false;
    bool tokenHasLetters = false;
    bool tokenHasDigits = false;

    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeFileCodePoint(value, index, codePoint)) {
            return false;
        }

        if (isFileLetter(codePoint)) {
            // В одном слове нельзя смешивать буквы и цифры: «Мас212тер»
            // считается повреждённым/подменённым текстом.
            if (tokenHasDigits) {
                return false;
            }
            hasLetterOrDigit = true;
            tokenHasLetters = true;
            previousWasLetter = true;
            continue;
        }

        if (isFileDigit(codePoint)) {
            if (tokenHasLetters) {
                return false;
            }
            hasLetterOrDigit = true;
            tokenHasDigits = true;
            previousWasLetter = false;
            continue;
        }

        if (codePoint == 0x20U || isFilePunctuation(codePoint)) {
            tokenHasLetters = false;
            tokenHasDigits = false;
            previousWasLetter = false;
            continue;
        }

        if (isFileCombiningMark(codePoint) && previousWasLetter) {
            continue;
        }

        return false;
    }

    return hasLetterOrDigit;
}

bool isValidStatePersonName(std::string_view value) noexcept {
    if (value.empty() || value.size() > 100 || !isValidFileUtf8(value)) {
        return false;
    }

    std::size_t index = 0;
    bool hasLetter = false;
    bool previousWasLetter = false;

    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeFileCodePoint(value, index, codePoint)) {
            return false;
        }

        if (isFileLetter(codePoint)) {
            hasLetter = true;
            previousWasLetter = true;
        } else if (codePoint == 0x20U || codePoint == 0x2DU ||
                   codePoint == 0x27U || codePoint == 0x2EU ||
                   codePoint == 0x2019U) {
            previousWasLetter = false;
        } else if (isFileCombiningMark(codePoint) && previousWasLetter) {
            // Combining diacritics are accepted only after a letter.
        } else {
            return false;
        }
    }

    return hasLetter;
}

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

    if (input.bad() || (line.empty() && input.eof())) {
        throw InvalidDataException(
            std::format(
                "Неожиданный конец файла при чтении: {}.",
                description
            )
        );
    }

    // Поддержка файлов, сохранённых в Windows-формате CRLF.
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    // UTF-8 BOM допускается только перед первой строкой файла.
    constexpr std::string_view utf8Bom = "\xEF\xBB\xBF";
    if (allowUtf8Bom && line.starts_with(utf8Bom)) {
        line.erase(0, utf8Bom.size());
    }

    if (line.empty()) {
        throw InvalidDataException(
            std::format(
                "Обнаружена пустая строка вместо записи: {}.",
                description
            )
        );
    }

    if (!isValidFileUtf8(line)) {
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

template <typename Parser>
void parseExactLine(
    const std::string& line,
    std::string_view description,
    Parser&& parser
) {
    std::istringstream input(line);
    parser(input);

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
    const auto conversion = std::from_chars(
        token.data(),
        token.data() + token.size(),
        value
    );

    if (conversion.ec != std::errc{} ||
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

    char delimiter = '\0';
    if (!input.get(delimiter) || delimiter != '"') {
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

    if (!isValidFileUtf8(value)) {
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

    if (!isValidStateText(record.title, 150)) {
        throw InvalidDataException(
            std::format(
                "Название спектакля с ID {} содержит недопустимые символы "
                "или смешивает буквы и цифры внутри одного слова.",
                record.id
            )
        );
    }

    if (!isValidStatePersonName(record.director)) {
        throw InvalidDataException(
            std::format(
                "Имя режиссёра в записи спектакля с ID {} содержит "
                "недопустимые символы.",
                record.id
            )
        );
    }

    if (!isValidStateText(record.genre, 80)) {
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

PerformanceRecord readPerformanceRecord(
    std::istream& input,
    std::size_t recordNumber
) {
    PerformanceRecord record;
    const std::string line = readRequiredLine(
        input,
        std::format("спектакль №{}", recordNumber + 1)
    );

    parseExactLine(
        line,
        std::format("спектакль №{}", recordNumber + 1),
        [&record](std::istream& lineInput) {
            std::string keyword;

            if (!(lineInput >> keyword) || keyword != "PERFORMANCE") {
                throw InvalidDataException(
                    "Ожидалась запись PERFORMANCE."
                );
            }

            record.id = readIntegerToken<std::size_t>(lineInput, "ID спектакля");

            if (!(lineInput >> record.type)) {
                throw InvalidDataException(
                    "Отсутствует тип спектакля."
                );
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
    );

    return record;
}

HallRecord readHallRecord(
    std::istream& input,
    std::size_t recordNumber
) {
    HallRecord record;
    const std::string line = readRequiredLine(
        input,
        std::format("зал №{}", recordNumber + 1)
    );

    parseExactLine(
        line,
        std::format("зал №{}", recordNumber + 1),
        [&record](std::istream& lineInput) {
            std::string keyword;

            if (!(lineInput >> keyword) || keyword != "HALL") {
                throw InvalidDataException(
                    "Ожидалась запись HALL."
                );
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
    );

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
        if (performanceDuration > maxRepertoireMinutes - totalDuration) {
            throw InvalidDataException(
                std::format(
                    "Длительность репертуара зала №{} превышает {} минут.",
                    record.number,
                    maxRepertoireMinutes
                )
            );
        }

        totalDuration += performanceDuration;
        hall.getPerformances().add(catalog[id]);
    }

    return hall;
}

std::size_t readSectionCount(
    std::istream& input,
    std::string_view expectedMarker,
    std::string_view description
) {
    const std::string line = readRequiredLine(input, description);
    std::size_t count = 0;

    parseExactLine(
        line,
        description,
        [&count, expectedMarker, description](std::istream& lineInput) {
            std::string marker;

            if (!(lineInput >> marker) || marker != expectedMarker) {
                throw InvalidDataException(
                    std::format(
                        "Ожидался маркер секции {}.",
                        expectedMarker
                    )
                );
            }

            count = readIntegerToken<std::size_t>(
                lineInput,
                std::format("количество записей: {}", description)
            );

            if (count > maxRecords) {
                throw InvalidDataException(
                    std::format(
                        "Количество записей «{}» превышает допустимый предел {}.",
                        description,
                        maxRecords
                    )
                );
            }
        }
    );

    return count;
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
    int version = 0;

    parseExactLine(
        line,
        "заголовок файла",
        [&version](std::istream& lineInput) {
            std::string signature;

            if (!(lineInput >> signature) || signature != "THEATER_STATE") {
                throw InvalidDataException(
                    "Неверная сигнатура файла состояния. Ожидался THEATER_STATE."
                );
            }

            version = readIntegerToken<int>(lineInput, "версия файла");
        }
    );

    if (version != formatVersion) {
        throw InvalidDataException(
            std::format(
                "Неподдерживаемая версия файла состояния: {}. Ожидается версия {}.",
                version,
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

        if (record.links.size() > maxTotalRepertoireLinks - totalLinks) {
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
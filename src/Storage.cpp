
#include "../include/Storage.h"
#include "../include/InputValidation.h"

#include "../include/Ballet.h"
#include "../include/Musical.h"
#include "../include/Opera.h"
#include "../Exceptions/InvalidDataException.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

namespace {
namespace fs = std::filesystem;

bool prepareDirectory(const std::string& filePath) {
    std::error_code error;
    const fs::path parent = fs::path(filePath).parent_path();

    if (!parent.empty()) {
        fs::create_directories(parent, error);
    }

    return !error;
}

std::string currentTimestamp() {
    const auto now = std::chrono::system_clock::now();

    const std::time_t time =
        std::chrono::system_clock::to_time_t(now);

    std::tm localTime{};

#ifdef _WIN32
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif

    std::ostringstream result;
    result << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");

    return result.str();
}

std::string typeCode(const Performance& performance) {
    if (dynamic_cast<const Ballet*>(&performance)) {
        return "BALLET";
    }

    if (dynamic_cast<const Opera*>(&performance)) {
        return "OPERA";
    }

    if (dynamic_cast<const Musical*>(&performance)) {
        return "MUSICAL";
    }

    throw InvalidDataException("Неизвестный тип спектакля.");
}

int specialValue(const Performance& performance) {
    if (const auto* ballet =
            dynamic_cast<const Ballet*>(&performance)) {
        return ballet->getDancersCount();
    }

    if (const auto* opera =
            dynamic_cast<const Opera*>(&performance)) {
        return opera->getHasRecitatives() ? 1 : 0;
    }

    if (const auto* musical =
            dynamic_cast<const Musical*>(&performance)) {
        return musical->getHasLiveBand() ? 1 : 0;
    }

    throw InvalidDataException(
        "Не удалось определить характеристики спектакля.");
}

std::shared_ptr<Performance> makePerformance(
    const std::string& type,
    const std::string& title,
    const std::string& director,
    const std::string& genre,
    int duration,
    int ageRestriction,
    int special
) {
    std::shared_ptr<Performance> performance;

    if (type == "BALLET") {
        if (special <= 0) {
            throw InvalidDataException(
                "Некорректное количество танцоров в файле.");
        }

        performance = std::make_shared<Ballet>(
            title, director, duration, ageRestriction, special);

    } else if (type == "OPERA") {
        if (special != 0 && special != 1) {
            throw InvalidDataException(
                "Некорректное значение речитативов в файле.");
        }

        performance = std::make_shared<Opera>(
            title, director, duration, ageRestriction, special == 1);

    } else if (type == "MUSICAL") {
        if (special != 0 && special != 1) {
            throw InvalidDataException(
                "Некорректное значение живой группы в файле.");
        }

        performance = std::make_shared<Musical>(
            title, director, duration, ageRestriction, special == 1);

    } else {
        throw InvalidDataException(
            "В файле указан неизвестный тип спектакля.");
    }

    performance->setGenre(genre);

    return performance;
}

}

void Storage::log(
    const std::string& message,
    const std::string& path
) {
    if (!prepareDirectory(path)) {
        return;
    }

    std::ofstream output(path, std::ios::app);

    if (!output.is_open()) {
        return;
    }

    output << '[' << currentTimestamp() << "] "
           << message << '\n';

    output.flush();
}

bool Storage::save(
    const Collection<Hall>& halls,
    const Collection<std::shared_ptr<Performance>>& catalog,
    const std::string& path
) {
    const std::string temporaryPath = path + ".tmp";

    try {
        if (!prepareDirectory(path)) {
            log("ОШИБКА: не удалось создать папку для файла состояния.");
            return false;
        }

        std::set<int> hallNumbers;

        for (const Hall& hall : halls) {
            if (!hallNumbers.insert(hall.getNumber()).second) {
                throw InvalidDataException(
                    "Найдены повторяющиеся номера залов.");
            }

            if (hall.getTicketsSold() < 0 ||
                hall.getTicketsSold() > hall.getCapacity()) {
                throw InvalidDataException(
                    "Некорректное количество проданных билетов.");
            }
        }

        std::ofstream output(
            temporaryPath,
            std::ios::out | std::ios::trunc);

        if (!output.is_open()) {
            log(
                "ОШИБКА: не удалось открыть временный файл состояния для записи.");
            return false;
        }

        output << "THEATER_STATE 1\n";
        output << catalog.size() << '\n';

        for (std::size_t i = 0; i < catalog.size(); ++i) {
            const auto& performance = catalog[i];

            if (!performance) {
                throw InvalidDataException(
                    "Каталог содержит пустой указатель.");
            }

            output << i << ' '
                   << typeCode(*performance) << ' '
                   << std::quoted(performance->getTitle()) << ' '
                   << std::quoted(performance->getDirector()) << ' '
                   << std::quoted(performance->getGenre()) << ' '
                   << performance->getDuration() << ' '
                   << performance->getAgeRestriction() << ' '
                   << specialValue(*performance) << '\n';
        }

        output << halls.size() << '\n';

        for (const Hall& hall : halls) {
            output << hall.getNumber() << ' '
                   << hall.getCapacity() << ' '
                   << hall.getTicketsSold() << ' '
                   << hall.getPerformances().size();

            for (const auto& linkedPerformance :
                 hall.getPerformances()) {

                if (!linkedPerformance) {
                    throw InvalidDataException(
                        "Репертуар зала содержит пустой указатель.");
                }

                std::size_t performanceId = catalog.size();

                for (std::size_t i = 0; i < catalog.size(); ++i) {
                    if (catalog[i].get() == linkedPerformance.get()) {
                        performanceId = i;
                        break;
                    }
                }

                if (performanceId == catalog.size()) {
                    throw InvalidDataException(
                        "Репертуар ссылается на спектакль, "
                        "отсутствующий в каталоге.");
                }

                output << ' ' << performanceId;
            }

            output << '\n';
        }

        output.flush();

        if (!output.good()) {
            output.close();

            std::error_code ignored;
            fs::remove(temporaryPath, ignored);

            log("ОШИБКА: произошла ошибка записи файла состояния.");
            return false;
        }

        output.close();

        std::error_code error;

        const std::string backupPath = path + ".bak";

        fs::remove(backupPath, error);
        error.clear();

        if (fs::exists(path)) {
            fs::rename(path, backupPath, error);

            if (error) {
                fs::remove(temporaryPath);

                log(
                    "ОШИБКА: не удалось подготовить замену файла состояния: "
                    + error.message());

                return false;
            }
        }

        error.clear();

        fs::rename(temporaryPath, path, error);

        if (error) {
            std::error_code restoreError;

            if (fs::exists(backupPath)) {
                fs::rename(backupPath, path, restoreError);
            }

            fs::remove(temporaryPath);

            log(
                "ОШИБКА: не удалось завершить сохранение: "
                + error.message());

            return false;
        }

        fs::remove(backupPath, error);

        log("Состояние системы сохранено в файл " + path + ".");

        return true;

    } catch (const std::exception& exception) {
        std::error_code ignored;
        fs::remove(temporaryPath, ignored);

        log(
            std::string("ОШИБКА сохранения состояния: ")
            + exception.what());

        return false;
    }
}

bool Storage::load(
    Collection<Hall>& halls,
    Collection<std::shared_ptr<Performance>>& catalog,
    const std::string& path
) {
    try {
        std::ifstream input(path);

        if (!input.is_open()) {
            log(
                "ОШИБКА: не удалось открыть файл состояния "
                + path + " для чтения.");

            return false;
        }

        std::string signature;
        int version = 0;

        if (!(input >> signature >> version) ||
            signature != "THEATER_STATE" ||
            version != 1) {

            throw InvalidDataException(
                "Неверный заголовок или версия файла состояния.");
        }

        
        Collection<std::shared_ptr<Performance>> loadedCatalog;
        Collection<Hall> loadedHalls;

        std::size_t performanceCount = 0;

        if (!(input >> performanceCount) ||
            performanceCount > 10000) {

            throw InvalidDataException(
                "Некорректное количество спектаклей.");
        }

        std::set<std::size_t> performanceIds;

        for (std::size_t i = 0; i < performanceCount; ++i) {
            std::size_t id = 0;

            std::string type;
            std::string title;
            std::string director;
            std::string genre;

            int duration = 0;
            int ageRestriction = 0;
            int special = 0;

            if (!(input >> id
                       >> type
                       >> std::quoted(title)
                       >> std::quoted(director)
                       >> std::quoted(genre)
                       >> duration
                       >> ageRestriction
                       >> special)) {

                throw InvalidDataException(
                    "Ошибка чтения записи спектакля.");
            }

            if (id != i || !performanceIds.insert(id).second) {
                throw InvalidDataException(
                    "Обнаружен повторяющийся или некорректный ID спектакля.");
            }

            if (!isValidText(title, 150) ||
                !isValidPersonName(director) ||
                !isValidText(genre, 80) ||
                duration <= 0 ||
                ageRestriction < 0) {

                throw InvalidDataException(
                    "Обнаружены некорректные характеристики спектакля.");
            }

            loadedCatalog.add(
                makePerformance(
                    type,
                    title,
                    director,
                    genre,
                    duration,
                    ageRestriction,
                    special));
        }

        std::size_t hallCount = 0;

        if (!(input >> hallCount) || hallCount > 10000) {
            throw InvalidDataException(
                "Некорректное количество залов.");
        }

        std::set<int> hallNumbers;

        for (std::size_t i = 0; i < hallCount; ++i) {
            int number = 0;
            int capacity = 0;
            int ticketsSold = 0;

            std::size_t links = 0;

            if (!(input >> number
                       >> capacity
                       >> ticketsSold
                       >> links) ||
                links > 10000) {

                throw InvalidDataException(
                    "Ошибка чтения записи зала.");
            }

            if (number <= 0 ||
                capacity <= 0 ||
                ticketsSold < 0 ||
                ticketsSold > capacity) {

                throw InvalidDataException(
                    "Некорректные характеристики зала.");
            }

            if (!hallNumbers.insert(number).second) {
                throw InvalidDataException(
                    "В файле обнаружены повторяющиеся номера залов.");
            }

            Hall hall(number, capacity);

            hall.restoreTicketsSold(ticketsSold);

            int totalDuration = 0;

            for (std::size_t j = 0; j < links; ++j) {
                std::size_t id = 0;

                if (!(input >> id)) {
                    throw InvalidDataException(
                        "Ошибка чтения связи зала со спектаклем.");
                }

                if (id >= loadedCatalog.size()) {
                    throw InvalidDataException(
                        "Связь зала указывает на несуществующий спектакль.");
                }

                const auto& performance = loadedCatalog[id];

                totalDuration += performance->getDuration();

                if (totalDuration > 480) {
                    throw InvalidDataException(
                        "Длительность репертуара зала превышает 480 минут.");
                }

                hall.getPerformances().add(performance);
            }

            loadedHalls.add(std::move(hall));
        }

        input >> std::ws;

        if (!input.eof()) {
            throw InvalidDataException(
                "После данных состояния обнаружены лишние символы.");
        }

        // Замена текущих данных выполняется только после успешной проверки.
        halls = std::move(loadedHalls);
        catalog = std::move(loadedCatalog);

        log(
            "Состояние системы успешно загружено из файла "
            + path + ".");

        return true;

    } catch (const std::exception& exception) {
        log(
            std::string("ОШИБКА загрузки состояния: ")
            + exception.what());

        return false;
    }
}

bool Storage::createReport(
    const Collection<Hall>& halls,
    const Collection<std::shared_ptr<Performance>>& catalog,
    const std::string& path
) {
    try {
        if (!prepareDirectory(path)) {
            log("ОШИБКА: не удалось создать папку для отчёта.");
            return false;
        }

        std::ofstream output(
            path,
            std::ios::out | std::ios::trunc);

        if (!output.is_open()) {
            log(
                "ОШИБКА: не удалось открыть файл отчёта для записи.");
            return false;
        }

        output << "ОТЧЁТ ИНФОРМАЦИОННОЙ СИСТЕМЫ ТЕАТРА\n"
               << "Дата формирования: "
               << currentTimestamp() << "\n\n";

        output << "КАТАЛОГ СПЕКТАКЛЕЙ: "
               << catalog.size() << "\n";

        for (std::size_t i = 0; i < catalog.size(); ++i) {
            const auto& performance = catalog[i];

            if (!performance) {
                continue;
            }

            output << "\nID: " << i
                   << "\nТип: " << performance->getType()
                   << "\nНазвание: " << performance->getTitle()
                   << "\nРежиссёр: " << performance->getDirector()
                   << "\nЖанр: " << performance->getGenre()
                   << "\nДлительность: "
                   << performance->getDuration() << " мин."
                   << "\nВозрастное ограничение: "
                   << performance->getAgeRestriction() << "+\n";

            if (const auto* ballet =
                    dynamic_cast<const Ballet*>(performance.get())) {

                output << "Количество танцоров: "
                       << ballet->getDancersCount() << '\n';

            } else if (const auto* opera =
                           dynamic_cast<const Opera*>(performance.get())) {

                output << "Речитативы: "
                       << (opera->getHasRecitatives() ? "есть" : "нет")
                       << '\n';

            } else if (const auto* musical =
                           dynamic_cast<const Musical*>(performance.get())) {

                output << "Живая музыкальная группа: "
                       << (musical->getHasLiveBand() ? "есть" : "нет")
                       << '\n';
            }
        }

        output << "\nЗАЛЫ: " << halls.size() << "\n";

        for (const Hall& hall : halls) {
            output << "\nЗал №" << hall.getNumber()
                   << "\nВместимость: " << hall.getCapacity()
                   << "\nПродано билетов: " << hall.getTicketsSold()
                   << "\nСвободных мест: "
                   << hall.getCapacity() - hall.getTicketsSold()
                   << "\nРепертуар:\n";

            for (const auto& performance : hall.getPerformances()) {
                if (performance) {
                    output << " - "
                           << performance->getTitle() << '\n';
                }
            }
        }

        output.flush();

        if (!output.good()) {
            log(
                "ОШИБКА: не удалось полностью записать текстовый отчёт.");

            return false;
        }

        log("Текстовый отчёт сформирован: " + path + ".");

        return true;

    } catch (const std::exception& exception) {
        log(
            std::string("ОШИБКА формирования отчёта: ")
            + exception.what());

        return false;
    }
}

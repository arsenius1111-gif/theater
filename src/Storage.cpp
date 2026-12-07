#include "../include/Storage.h"

#include "../include/Logger.h"
#include "../include/Report.h"
#include "../include/StateIO.h"
#include "../Exceptions/InvalidDataException.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <system_error>
#include <utility>

namespace {

namespace fs = std::filesystem;

using Catalog = Storage::Catalog;

struct LoadedState {
    Catalog catalog;
    Collection<Hall> halls;
};

bool prepareDirectory(const std::string& filePath) {
    std::error_code error;
    const fs::path parent = fs::path(filePath).parent_path();

    if (!parent.empty()) {
        fs::create_directories(parent, error);
    }

    if (error) {
        Logger::error(
            "Не удалось создать папку " + parent.string()
            + ": " + error.message());
    }

    return !error;
}

void removeQuietly(const std::string& path) {
    std::error_code ignored;
    fs::remove(path, ignored);
}

void checkHallsBeforeSave(const Collection<Hall>& halls) {
    std::set<int> numbers;

    for (const Hall& hall : halls) {
        if (!numbers.insert(hall.getNumber()).second) {
            throw InvalidDataException(
                "Найдены повторяющиеся номера залов: "
                + std::to_string(hall.getNumber()) + ".");
        }

        if (hall.getTicketsSold() < 0 ||
            hall.getTicketsSold() > hall.getCapacity()) {
            throw InvalidDataException(
                "Некорректное количество проданных билетов в зале №"
                + std::to_string(hall.getNumber()) + ".");
        }
    }
}

bool writeStateFile(
    const std::string& path,
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    std::ofstream output(path, std::ios::out | std::ios::trunc);

    if (!output.is_open()) {
        Logger::error("Не удалось открыть файл для записи: " + path);
        return false;
    }

    StateIO::writeHeader(output);
    StateIO::writeCatalog(output, catalog);
    StateIO::writeHalls(output, halls, catalog);
    StateIO::writeFooter(output);

    output.flush();

    if (!output.good()) {
        Logger::error("Ошибка записи данных в файл: " + path);
        return false;
    }

    return true;
}

// Заменяет файл готовой временной копией; при сбое возвращает старый файл.
bool replaceFile(const std::string& temporary, const std::string& path) {
    std::error_code error;
    const std::string backup = path + ".bak";

    fs::remove(backup, error);
    error.clear();

    if (fs::exists(path)) {
        fs::rename(path, backup, error);

        if (error) {
            Logger::error(
                "Не удалось подготовить замену файла " + path
                + ": " + error.message());
            return false;
        }
    }

    fs::rename(temporary, path, error);

    if (error) {
        Logger::error(
            "Не удалось завершить сохранение файла " + path
            + ": " + error.message());

        std::error_code restoreError;

        if (fs::exists(backup)) {
            fs::rename(backup, path, restoreError);
        }

        return false;
    }

    fs::remove(backup, error);
    return true;
}

LoadedState parseState(std::istream& input) {
    LoadedState state;

    StateIO::readHeader(input);
    state.catalog = StateIO::readCatalog(input);
    state.halls = StateIO::readHalls(input, state.catalog);
    StateIO::readFooter(input);

    return state;
}

std::string countsText(const Collection<Hall>& halls, const Catalog& catalog) {
    return "спектаклей: " + std::to_string(catalog.size())
        + ", залов: " + std::to_string(halls.size());
}

}

bool Storage::ensureDataFiles() {
    if (!prepareDirectory(DataPaths::report)) {
        return false;
    }

    for (const std::string* path : {&DataPaths::report, &DataPaths::journal}) {
        if (fs::exists(*path)) {
            continue;
        }

        std::ofstream created(*path, std::ios::app);

        if (!created.is_open()) {
            Logger::error("Не удалось создать файл " + *path);
            return false;
        }
    }

    return true;
}

bool Storage::save(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const std::string& path
) {
    const std::string temporary = path + ".tmp";

    try {
        if (!prepareDirectory(path)) {
            return false;
        }

        checkHallsBeforeSave(halls);

        if (!writeStateFile(temporary, halls, catalog) ||
            !replaceFile(temporary, path)) {
            removeQuietly(temporary);
            Logger::error("Состояние системы не сохранено: " + path);
            return false;
        }

        Logger::info(
            "Состояние системы сохранено в " + path
            + " (" + countsText(halls, catalog) + ").");
        return true;

    } catch (const std::exception& error) {
        removeQuietly(temporary);
        Logger::exception("Сохранение состояния в " + path, error);
        return false;
    }
}

bool Storage::load(
    Collection<Hall>& halls,
    Catalog& catalog,
    const std::string& path
) {
    try {
        if (!fs::exists(path)) {
            Logger::error("Файл состояния не найден: " + path);
            return false;
        }

        std::ifstream input(path);

        if (!input.is_open()) {
            Logger::error("Не удалось открыть файл для чтения: " + path);
            return false;
        }

        LoadedState loaded = parseState(input);

        // Текущие данные заменяются только после полной проверки файла.
        halls = std::move(loaded.halls);
        catalog = std::move(loaded.catalog);

        Logger::info(
            "Состояние системы загружено из " + path
            + " (" + countsText(halls, catalog) + ").");
        return true;

    } catch (const std::exception& error) {
        Logger::exception(
            "Загрузка состояния из " + path
            + " отклонена, текущие данные не изменены", error);
        return false;
    }
}

bool Storage::createReport(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const std::string& path
) {
    try {
        if (!prepareDirectory(path)) {
            return false;
        }

        const std::string text = Report::build(halls, catalog);

        std::ofstream output(path, std::ios::out | std::ios::trunc);

        if (!output.is_open()) {
            Logger::error("Не удалось открыть файл отчёта: " + path);
            return false;
        }

        output << text;
        output.flush();

        if (!output.good()) {
            Logger::error("Не удалось полностью записать отчёт: " + path);
            return false;
        }

        Logger::info(
            "Отчёт сформирован: " + path
            + " (" + countsText(halls, catalog) + ").");
        return true;

    } catch (const std::exception& error) {
        Logger::exception("Формирование отчёта " + path, error);
        return false;
    }
}

bool Storage::quarantine(const std::string& path) {
    std::error_code error;
    const std::string target = path + ".broken";

    fs::remove(target, error);
    error.clear();
    fs::rename(path, target, error);

    if (error) {
        Logger::error(
            "Не удалось сохранить копию повреждённого файла "
            + path + ": " + error.message());
        return false;
    }

    Logger::warning("Повреждённый файл сохранён как " + target + ".");
    return true;
}
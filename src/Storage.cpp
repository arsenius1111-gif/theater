#include "../include/Storage.h"

#include "../include/Logger.h"
#include "../include/Report.h"
#include "../include/StateIO.h"

#include "../Exceptions/InvalidDataException.h"

#include <array>
#include <filesystem>
#include <format>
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

bool prepareDirectory(const fs::path& filePath) {
    std::error_code error;
    const fs::path parent = filePath.parent_path();

    if (!parent.empty()) {
        fs::create_directories(parent, error);
    }

    if (error) {
        Logger::error(
            std::format(
                "Не удалось создать папку {}: {}",
                parent.string(),
                error.message()
            )
        );
    }

    return !error;
}

void removeQuietly(const fs::path& path) {
    std::error_code ignored;
    fs::remove(path, ignored);
}

void checkHallsBeforeSave(const Collection<Hall>& halls) {
    std::set<int> numbers;

    for (const Hall& hall : halls) {
        if (!numbers.insert(hall.getNumber()).second) {
            throw InvalidDataException(
                std::format(
                    "Найдены повторяющиеся номера залов: {}.",
                    hall.getNumber()
                )
            );
        }

        if (hall.getTicketsSold() < 0 ||
            hall.getTicketsSold() > hall.getCapacity()) {
            throw InvalidDataException(
                std::format(
                    "Некорректное количество проданных билетов "
                    "в зале №{}.",
                    hall.getNumber()
                )
            );
        }
    }
}

bool writeStateFile(
    const fs::path& path,
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    std::ofstream output(path, std::ios::out | std::ios::trunc);

    if (!output.is_open()) {
        Logger::error(
            std::format(
                "Не удалось открыть файл для записи: {}",
                path.string()
            )
        );
        return false;
    }

    StateIO::writeHeader(output);
    StateIO::writeCatalog(output, catalog);
    StateIO::writeHalls(output, halls, catalog);
    StateIO::writeFooter(output);

    output.flush();

    if (!output.good()) {
        Logger::error(
            std::format(
                "Ошибка записи данных в файл: {}",
                path.string()
            )
        );
        return false;
    }

    return true;
}

bool replaceFile(
    const fs::path& temporary,
    const fs::path& path
) {
    std::error_code error;
    const fs::path backup = path.string() + ".bak";

    fs::remove(backup, error);
    error.clear();

    const bool targetExists = fs::exists(path, error);

    if (error) {
        Logger::error(
            std::format(
                "Не удалось проверить файл {}: {}",
                path.string(),
                error.message()
            )
        );
        return false;
    }

    if (targetExists) {
        fs::rename(path, backup, error);

        if (error) {
            Logger::error(
                std::format(
                    "Не удалось подготовить замену файла {}: {}",
                    path.string(),
                    error.message()
                )
            );
            return false;
        }
    }

    fs::rename(temporary, path, error);

    if (error) {
        Logger::error(
            std::format(
                "Не удалось завершить сохранение файла {}: {}",
                path.string(),
                error.message()
            )
        );

        if (std::error_code restoreError;
            fs::exists(backup, restoreError) && !restoreError) {
            fs::rename(backup, path, restoreError);

            if (restoreError) {
                Logger::error(
                    std::format(
                        "Не удалось восстановить резервную копию {}: {}",
                        backup.string(),
                        restoreError.message()
                    )
                );
            }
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

std::string countsText(
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    return std::format(
        "спектаклей: {}, залов: {}",
        catalog.size(),
        halls.size()
    );
}

}

bool Storage::ensureDataFiles() {
    if (!prepareDirectory(DataPaths::report)) {
        return false;
    }

    const std::array<fs::path, 2> files{
        DataPaths::report,
        DataPaths::journal
    };

    for (const fs::path& path : files) {
        std::error_code error;
        const bool fileExists = fs::exists(path, error);

        if (error) {
            Logger::error(
                std::format(
                    "Не удалось проверить файл {}: {}",
                    path.string(),
                    error.message()
                )
            );
            return false;
        }

        if (fileExists) {
            continue;
        }

        std::ofstream created(path, std::ios::app);

        if (!created.is_open()) {
            Logger::error(
                std::format(
                    "Не удалось создать файл {}",
                    path.string()
                )
            );
            return false;
        }
    }

    return true;
}

bool Storage::save(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const fs::path& path
) {
    const fs::path temporary = path.string() + ".tmp";

    try {
        if (!prepareDirectory(path)) {
            return false;
        }

        checkHallsBeforeSave(halls);

        if (!writeStateFile(temporary, halls, catalog) ||
            !replaceFile(temporary, path)) {
            removeQuietly(temporary);

            Logger::error(
                std::format(
                    "Состояние системы не сохранено: {}",
                    path.string()
                )
            );
            return false;
        }

        Logger::info(
            std::format(
                "Состояние системы сохранено в {} ({}).",
                path.string(),
                countsText(halls, catalog)
            )
        );

        return true;

    } catch (const InvalidDataException& error) {
        removeQuietly(temporary);

        Logger::exception(
            std::format(
                "Сохранение состояния в {}",
                path.string()
            ),
            error
        );

        return false;

    } catch (const fs::filesystem_error& error) {
        removeQuietly(temporary);

        Logger::exception(
            std::format(
                "Ошибка файловой системы при сохранении {}",
                path.string()
            ),
            error
        );

        return false;
    }
}

bool Storage::load(
    Collection<Hall>& halls,
    Catalog& catalog,
    const fs::path& path
) {
    try {
        std::error_code error;
        const bool fileExists = fs::exists(path, error);

        if (error) {
            Logger::error(
                std::format(
                    "Не удалось проверить файл состояния {}: {}",
                    path.string(),
                    error.message()
                )
            );
            return false;
        }

        if (!fileExists) {
            Logger::error(
                std::format(
                    "Файл состояния не найден: {}",
                    path.string()
                )
            );
            return false;
        }

        const bool regularFile = fs::is_regular_file(path, error);

        if (error) {
            Logger::error(
                std::format(
                    "Не удалось определить тип файла состояния {}: {}",
                    path.string(),
                    error.message()
                )
            );
            return false;
        }

        if (!regularFile) {
            Logger::error(
                std::format(
                    "Путь состояния не является обычным файлом: {}",
                    path.string()
                )
            );
            return false;
        }

        // Бинарный режим нужен, чтобы проверять исходные байты UTF-8
        // и самостоятельно обрабатывать окончания строк LF/CRLF.
        std::ifstream input(path, std::ios::in | std::ios::binary);

        if (!input.is_open()) {
            Logger::error(
                std::format(
                    "Не удалось открыть файл для чтения: {}",
                    path.string()
                )
            );
            return false;
        }

        LoadedState loaded = parseState(input);

        if (input.bad()) {
            throw InvalidDataException(
                "Во время чтения файла состояния произошла ошибка ввода-вывода."
            );
        }

        // Текущие коллекции заменяются только после полной проверки файла.
        halls = std::move(loaded.halls);
        catalog = std::move(loaded.catalog);

        Logger::info(
            std::format(
                "Состояние системы загружено из {} ({}).",
                path.string(),
                countsText(halls, catalog)
            )
        );

        return true;

    } catch (const InvalidDataException& error) {
        Logger::exception(
            std::format(
                "Загрузка состояния из {} отклонена, "
                "текущие данные не изменены",
                path.string()
            ),
            error
        );

        return false;

    } catch (const fs::filesystem_error& error) {
        Logger::exception(
            std::format(
                "Ошибка файловой системы при загрузке {}",
                path.string()
            ),
            error
        );

        return false;
    }
}

bool Storage::createReport(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const fs::path& path
) {
    try {
        if (!prepareDirectory(path)) {
            return false;
        }

        const std::string reportText = Report::build(halls, catalog);

        std::ofstream output(
            path,
            std::ios::out | std::ios::trunc
        );

        if (!output.is_open()) {
            Logger::error(
                std::format(
                    "Не удалось открыть файл отчёта: {}",
                    path.string()
                )
            );
            return false;
        }

        output << reportText;
        output.flush();

        if (!output.good()) {
            Logger::error(
                std::format(
                    "Не удалось полностью записать отчёт: {}",
                    path.string()
                )
            );
            return false;
        }

        Logger::info(
            std::format(
                "Отчёт сформирован: {} ({}).",
                path.string(),
                countsText(halls, catalog)
            )
        );

        return true;

    } catch (const InvalidDataException& error) {
        Logger::exception(
            std::format(
                "Ошибка данных при формировании отчёта {}",
                path.string()
            ),
            error
        );

        return false;

    } catch (const fs::filesystem_error& error) {
        Logger::exception(
            std::format(
                "Ошибка файловой системы при формировании отчёта {}",
                path.string()
            ),
            error
        );

        return false;
    }
}

bool Storage::quarantine(const fs::path& path) {
    std::error_code error;
    const fs::path target = path.string() + ".broken";

    fs::remove(target, error);
    error.clear();

    fs::rename(path, target, error);

    if (error) {
        Logger::error(
            std::format(
                "Не удалось сохранить копию повреждённого файла {}: {}",
                path.string(),
                error.message()
            )
        );
        return false;
    }

    Logger::warning(
        std::format(
            "Повреждённый файл сохранён как {}.",
            target.string()
        )
    );

    return true;
}
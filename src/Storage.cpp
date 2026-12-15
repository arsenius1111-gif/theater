
#include "../include/Storage.h"

#include "../include/DomainRules.h"
#include "../include/FileOperations.h"
#include "../include/InputValidation.h"
#include "../include/Logger.h"
#include "../include/PerformanceTraits.h"
#include "../include/Report.h"
#include "../include/StateIO.h"

#include "../Exceptions/InvalidDataException.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <utility>

namespace {

namespace fs = std::filesystem;

using Catalog = Storage::Catalog;

struct LoadedState {
    Catalog catalog;
    Collection<Hall> halls;
};

void validatePerformance(
    const std::shared_ptr<Performance>& performance,
    std::unordered_set<const Performance*>& catalogItems
) {
    if (!performance) {
        throw InvalidDataException("Каталог содержит пустую запись.");
    }

    if (!isValidText(performance->getTitle(), 150) ||
        !isValidPersonName(performance->getDirector()) ||
        !isValidText(performance->getGenre(), 80)) {
        throw InvalidDataException(
            "В каталоге обнаружен спектакль с некорректными текстовыми данными."
        );
    }

    if (performance->getDuration() <= 0 ||
        performance->getAgeRestriction() < 0) {
        throw InvalidDataException(
            "В каталоге обнаружены некорректные характеристики спектакля."
        );
    }

    static_cast<void>(PerformanceTraits::typeCode(*performance));
    catalogItems.insert(performance.get());
}

void validateCatalog(
    const Catalog& catalog,
    std::unordered_set<const Performance*>& catalogItems
) {
    for (const auto& performance : catalog) {
        validatePerformance(performance, catalogItems);
    }
}

void validateHallProperties(
    const Hall& hall,
    std::unordered_set<int>& hallNumbers
) {
    if (hall.getNumber() <= 0 ||
        hall.getCapacity() <= 0 ||
        hall.getTicketsSold() < 0 ||
        hall.getTicketsSold() > hall.getCapacity()) {
        throw InvalidDataException(
            std::format(
                "В зале №{} обнаружены некорректные характеристики.",
                hall.getNumber()
            )
        );
    }

    if (!hallNumbers.insert(hall.getNumber()).second) {
        throw InvalidDataException(
            std::format(
                "Обнаружен повторяющийся номер зала: {}.",
                hall.getNumber()
            )
        );
    }
}

void validateHallRepertoire(
    const Hall& hall,
    const std::unordered_set<const Performance*>& catalogItems,
    std::size_t& totalLinks
) {
    const auto& repertoire = hall.getPerformances();

    if (const std::size_t remainingLinks =
            DomainRules::maxTotalRepertoireLinks - totalLinks;
        repertoire.size() > DomainRules::maxRecords ||
        repertoire.size() > remainingLinks) {
        throw InvalidDataException(
            "Общее количество связей залов со спектаклями превышает допустимый предел."
        );
    }

    totalLinks += repertoire.size();

    int totalDuration = 0;

    for (const auto& performance : repertoire) {
        if (!performance ||
            !catalogItems.contains(performance.get())) {
            throw InvalidDataException(
                std::format(
                    "Репертуар зала №{} содержит отсутствующий в каталоге спектакль.",
                    hall.getNumber()
                )
            );
        }

        if (!DomainRules::canAddRepertoireDuration(
                totalDuration,
                performance->getDuration())) {
            throw InvalidDataException(
                std::format(
                    "Длительность репертуара зала №{} превышает {} минут.",
                    hall.getNumber(),
                    DomainRules::maxRepertoireMinutes
                )
            );
        }

        totalDuration += performance->getDuration();
    }
}

void validateHall(
    const Hall& hall,
    const std::unordered_set<const Performance*>& catalogItems,
    std::unordered_set<int>& hallNumbers,
    std::size_t& totalLinks
) {
    validateHallProperties(hall, hallNumbers);
    validateHallRepertoire(hall, catalogItems, totalLinks);
}

void validateState(
    const Collection<Hall>& halls,
    const Catalog& catalog
) {
    if (catalog.size() > DomainRules::maxRecords ||
        halls.size() > DomainRules::maxRecords) {
        throw InvalidDataException(
            "Количество записей превышает допустимый предел."
        );
    }

    std::unordered_set<const Performance*> catalogItems;
    catalogItems.reserve(catalog.size());
    validateCatalog(catalog, catalogItems);

    std::unordered_set<int> hallNumbers;
    hallNumbers.reserve(halls.size());

    std::size_t totalLinks = 0;

    for (const Hall& hall : halls) {
        validateHall(
            hall,
            catalogItems,
            hallNumbers,
            totalLinks
        );
    }
}

LoadedState parseState(std::istream& input) {
    LoadedState state;

    StateIO::readHeader(input);
    state.catalog = StateIO::readCatalog(input);
    state.halls = StateIO::readHalls(input, state.catalog);
    StateIO::readFooter(input);

    if (input.bad()) {
        throw std::ios_base::failure(
            "Ошибка чтения файла состояния."
        );
    }

    validateState(state.halls, state.catalog);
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

template <typename Operation>
bool executeStorageOperation(
    std::string_view operationName,
    const fs::path& path,
    std::string_view streamErrorDescription,
    std::string_view filesystemErrorDescription,
    std::string_view formatErrorDescription,
    Operation&& operation
) {
    try {
        return std::forward<Operation>(operation)();
    } catch (const std::ios_base::failure& error) {
        Logger::exception(
            std::format(
                "{}: {} {}",
                operationName,
                streamErrorDescription,
                path.string()
            ),
            error
        );
    } catch (const fs::filesystem_error& error) {
        Logger::exception(
            std::format(
                "{}: {} {}",
                operationName,
                filesystemErrorDescription,
                path.string()
            ),
            error
        );
    } catch (const std::format_error& error) {
        Logger::exception(
            std::format(
                "{}: {} {}",
                operationName,
                formatErrorDescription,
                path.string()
            ),
            error
        );
    }

    return false;
}

bool performStateWrite(
    const fs::path& path,
    const Collection<Hall>& halls,
    const Catalog& catalog,
    std::string_view operationName
) {
    validateState(halls, catalog);

    std::string errorMessage;

    if (const bool written = FileOperations::writeAtomically(
            path,
            [&halls, &catalog](std::ostream& output) {
                StateIO::writeHeader(output);
                StateIO::writeCatalog(output, catalog);
                StateIO::writeHalls(output, halls, catalog);
                StateIO::writeFooter(output);
            },
            errorMessage
        ); !written) {
        Logger::error(
            std::format(
                "{} не выполнено: {}",
                operationName,
                errorMessage
            )
        );
        return false;
    }

    Logger::info(
        std::format(
            "{}: {} ({}).",
            operationName,
            path.string(),
            countsText(halls, catalog)
        )
    );

    return true;
}

bool writeStateFile(
    const fs::path& path,
    const Collection<Hall>& halls,
    const Catalog& catalog,
    std::string_view operationName
) {
    try {
        return executeStorageOperation(
            operationName,
            path,
            "ошибка потока для",
            "ошибка файловой системы для",
            "ошибка форматирования для",
            [&path, &halls, &catalog, operationName]() {
                return performStateWrite(
                    path,
                    halls,
                    catalog,
                    operationName
                );
            }
        );
    } catch (const InvalidDataException& error) {
        Logger::exception(
            std::format(
                "{}: {}",
                operationName,
                path.string()
            ),
            error
        );

        return false;
    }
}

bool readStateSnapshot(
    const fs::path& path,
    LoadedState& loaded,
    std::string_view operationName
) {
    std::ifstream input;

    if (std::string errorMessage;
        !FileOperations::openInputFile(
            path,
            input,
            errorMessage
        )) {
        Logger::error(
            std::format(
                "{} отменена: {}",
                operationName,
                errorMessage
            )
        );

        return false;
    }

    try {
        return executeStorageOperation(
            operationName,
            path,
            "ошибка чтения",
            "ошибка файловой системы для",
            "ошибка разбора",
            [&input, &loaded]() {
                loaded = parseState(input);
                return true;
            }
        );
    } catch (const InvalidDataException& error) {
        Logger::exception(
            std::format(
                "{} отклонена; данные не применены",
                operationName
            ),
            error
        );

        fs::path quarantinedPath;

        if (std::string quarantineError;
            FileOperations::quarantine(
                path,
                quarantinedPath,
                quarantineError
            )) {
            Logger::warning(
                std::format(
                    "Повреждённый файл сохранён: {}.",
                    quarantinedPath.string()
                )
            );
        } else {
            Logger::error(quarantineError);
        }

        return false;
    }
}

bool performReportCreation(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const fs::path& path
) {
    validateState(halls, catalog);

    const std::string reportText =
        Report::build(halls, catalog);

    std::string errorMessage;

    if (const bool written = FileOperations::writeAtomically(
            path,
            [&reportText](std::ostream& output) {
                output << reportText;
            },
            errorMessage
        ); !written) {
        Logger::error(
            std::format(
                "Формирование отчёта отменено: {}",
                errorMessage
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
}

bool loadStateFile(
    Collection<Hall>& halls,
    Catalog& catalog,
    const fs::path& path,
    std::string_view operationName
) {
    LoadedState loaded;

    if (!readStateSnapshot(path, loaded, operationName)) {
        return false;
    }

    // Данные применяются только после полного разбора и проверки.
    halls = std::move(loaded.halls);
    catalog = std::move(loaded.catalog);

    Logger::info(
        std::format(
            "{}: {} ({}).",
            operationName,
            path.string(),
            countsText(halls, catalog)
        )
    );

    return true;
}

} // namespace

bool Storage::ensureDataFiles() {
    std::string errorMessage;

    if (!FileOperations::ensureParentDirectory(
            DataPaths::report,
            errorMessage)) {
        Logger::error(errorMessage);
        return false;
    }

    for (const std::string& path : {
            DataPaths::report,
            DataPaths::journal
        }) {
        errorMessage.clear();

        if (!FileOperations::ensureFileExists(
                path,
                errorMessage)) {
            Logger::error(errorMessage);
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
    return writeStateFile(
        path,
        halls,
        catalog,
        "Сохранение состояния"
    );
}

bool Storage::load(
    Collection<Hall>& halls,
    Catalog& catalog,
    const fs::path& path
) {
    return loadStateFile(
        halls,
        catalog,
        path,
        "Загрузка состояния"
    );
}

bool Storage::exportState(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const fs::path& path
) {
    return writeStateFile(
        path,
        halls,
        catalog,
        "Экспорт состояния"
    );
}

bool Storage::importState(
    Collection<Hall>& halls,
    Catalog& catalog,
    const fs::path& path
) {
    LoadedState imported;

    if (!readStateSnapshot(
            path,
            imported,
            "Импорт состояния")) {
        return false;
    }

    // Сначала надёжно сохраняем импорт во внутренний файл.
    // Только после успешной записи меняем активные коллекции.
    if (!writeStateFile(
            DataPaths::state,
            imported.halls,
            imported.catalog,
            "Сохранение импортированного состояния")) {
        return false;
    }

    halls = std::move(imported.halls);
    catalog = std::move(imported.catalog);

    Logger::info(
        std::format(
            "Импорт состояния завершён: {} ({}).",
            path.string(),
            countsText(halls, catalog)
        )
    );

    return true;
}

bool Storage::createReport(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const fs::path& path
) {
    try {
        return executeStorageOperation(
            "Формирование отчёта",
            path,
            "ошибка потока",
            "ошибка файловой системы",
            "ошибка форматирования",
            [&halls, &catalog, &path]() {
                return performReportCreation(
                    halls,
                    catalog,
                    path
                );
            }
        );
    } catch (const InvalidDataException& error) {
        Logger::exception(
            std::format(
                "Формирование отчёта: {}",
                path.string()
            ),
            error
        );

        return false;
    }
}

bool Storage::quarantine(const fs::path& path) {
    fs::path quarantinedPath;

    if (std::string errorMessage;
        !FileOperations::quarantine(
            path,
            quarantinedPath,
            errorMessage
        )) {
        Logger::error(errorMessage);
        return false;
    }

    Logger::warning(
        std::format(
            "Повреждённый файл сохранён: {}.",
            quarantinedPath.string()
        )
    );

    return true;
}

#ifndef THEATER_STORAGE_H
#define THEATER_STORAGE_H

#include "Collection.h"
#include "DataPaths.h"
#include "Hall.h"
#include "Performance.h"

#include <filesystem>
#include <memory>

class Storage {
public:
using Catalog = Collection<std::shared_ptr<Performance>>;

static bool ensureDataFiles();

static bool save(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const std::filesystem::path& path = DataPaths::state
);

static bool load(
    Collection<Hall>& halls,
    Catalog& catalog,
    const std::filesystem::path& path = DataPaths::state
);

static bool createReport(
    const Collection<Hall>& halls,
    const Catalog& catalog,
    const std::filesystem::path& path = DataPaths::report
);

static bool quarantine(
    const std::filesystem::path& path = DataPaths::state
);
};

#endif
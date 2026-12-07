#ifndef THEATER_STORAGE_H
#define THEATER_STORAGE_H

#include "Collection.h"
#include "DataPaths.h"
#include "Hall.h"
#include "Performance.h"

#include <memory>
#include <string>

class Storage {
public:
    using Catalog = Collection<std::shared_ptr<Performance>>;

    static bool ensureDataFiles();

    static bool save(
        const Collection<Hall>& halls,
        const Catalog& catalog,
        const std::string& path = DataPaths::state
    );

    static bool load(
        Collection<Hall>& halls,
        Catalog& catalog,
        const std::string& path = DataPaths::state
    );

    static bool createReport(
        const Collection<Hall>& halls,
        const Catalog& catalog,
        const std::string& path = DataPaths::report
    );

    static bool quarantine(const std::string& path = DataPaths::state);
};

#endif

#ifndef THEATER_STORAGE_H
#define THEATER_STORAGE_H

#include "Collection.h"
#include "Hall.h"
#include "Performance.h"

#include <memory>
#include <string>

class Storage {
public:
    static bool save(
        const Collection<Hall>& halls,
        const Collection<std::shared_ptr<Performance>>& catalog,
        const std::string& path = "data/state.txt"
    );

    static bool load(
        Collection<Hall>& halls,
        Collection<std::shared_ptr<Performance>>& catalog,
        const std::string& path = "data/state.txt"
    );

    static bool createReport(
        const Collection<Hall>& halls,
        const Collection<std::shared_ptr<Performance>>& catalog,
        const std::string& path = "data/report.txt"
    );

    static void log(
        const std::string& message,
        const std::string& path = "data/journal.log"
    );
};

#endif

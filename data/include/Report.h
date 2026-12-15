#ifndef THEATER_REPORT_H
#define THEATER_REPORT_H

#include "Collection.h"
#include "Hall.h"
#include "Performance.h"

#include <memory>
#include <string>

namespace Report {

std::string build(
    const Collection<Hall>& halls,
    const Collection<std::shared_ptr<Performance>>& catalog);

}

#endif
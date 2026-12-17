#ifndef THEATER_STL_MENU_H
#define THEATER_STL_MENU_H

#include "Collection.h"
#include "Hall.h"
#include "Performance.h"

#include <memory>

class STLMenu {
public:
    static void run(
        Collection<Hall>& halls,
        Collection<std::shared_ptr<Performance>>& catalog
    );
};

#endif

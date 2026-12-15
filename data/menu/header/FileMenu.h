#ifndef FILEMENU_H
#define FILEMENU_H

#include "Hall.h"
#include "Performance.h"
#include "Collection.h"
#include <memory>

class FileMenu {
public:
    static void run(
        Collection<Hall>& halls,
        Collection<std::shared_ptr<Performance>>& catalog);
};

#endif
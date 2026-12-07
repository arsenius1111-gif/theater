#include "../include/PerformanceTraits.h"

#include "../include/Ballet.h"
#include "../include/Musical.h"
#include "../include/Opera.h"
#include "../Exceptions/InvalidDataException.h"

namespace PerformanceTraits {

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
    if (const auto* ballet = dynamic_cast<const Ballet*>(&performance)) {
        return ballet->getDancersCount();
    }

    if (const auto* opera = dynamic_cast<const Opera*>(&performance)) {
        return opera->getHasRecitatives() ? 1 : 0;
    }

    if (const auto* musical = dynamic_cast<const Musical*>(&performance)) {
        return musical->getHasLiveBand() ? 1 : 0;
    }

    throw InvalidDataException(
        "Не удалось определить характеристики спектакля.");
}

std::string specialDescription(const Performance& performance) {
    if (const auto* ballet = dynamic_cast<const Ballet*>(&performance)) {
        return "Количество танцоров: "
            + std::to_string(ballet->getDancersCount());
    }

    if (const auto* opera = dynamic_cast<const Opera*>(&performance)) {
        return std::string("Речитативы: ")
            + (opera->getHasRecitatives() ? "есть" : "нет");
    }

    if (const auto* musical = dynamic_cast<const Musical*>(&performance)) {
        return std::string("Живая музыкальная группа: ")
            + (musical->getHasLiveBand() ? "есть" : "нет");
    }

    return "Особые характеристики не определены";
}

}
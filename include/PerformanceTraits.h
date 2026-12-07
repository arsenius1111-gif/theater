#ifndef THEATER_PERFORMANCE_TRAITS_H
#define THEATER_PERFORMANCE_TRAITS_H

#include "Performance.h"

#include <string>

namespace PerformanceTraits {

std::string typeCode(const Performance& performance);

int specialValue(const Performance& performance);

std::string specialDescription(const Performance& performance);

}

#endif
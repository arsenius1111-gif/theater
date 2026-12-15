#ifndef THEATER_INPUT_VALIDATION_H
#define THEATER_INPUT_VALIDATION_H

#include "TextValidation.h"

#include <string>
#include <string_view>

inline bool isValidText(
    std::string_view value,
    std::size_t maxLength = 120
) noexcept {
    return TextValidation::isValidText(value, maxLength);
}

inline bool isValidPersonName(std::string_view value) noexcept {
    return TextValidation::isValidPersonName(value);
}

inline std::string trimText(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return {};
    }

    const auto last = value.find_last_not_of(" \t\r\n");
    return std::string(value.substr(0, last - first + 1));
}

#endif

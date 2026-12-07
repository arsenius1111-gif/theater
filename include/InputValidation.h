#ifndef THEATER_INPUT_VALIDATION_H
#define THEATER_INPUT_VALIDATION_H

#include <cctype>
#include <string>
#include <string_view>

inline bool isValidText(
    const std::string& value,
    std::size_t maxLength = 120
) {
    if (value.empty() || value.size() > maxLength) {
        return false;
    }

    bool hasVisible = false;

    for (unsigned char ch : value) {
        if (ch < 32 || ch == 127) {
            return false;
        }

        if (!std::isspace(ch)) {
            hasVisible = true;
        }
    }

    return hasVisible;
}

inline bool isValidPersonName(const std::string& value) {
    if (!isValidText(value, 100)) {
        return false;
    }

    for (unsigned char ch : value) {
        if (ch < 128 &&
            !(std::isalpha(ch) ||
              std::isspace(ch) ||
              ch == '-' ||
              ch == '\'' ||
              ch == '.')) {
            return false;
        }
    }

    return true;
}

inline std::string trimText(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return {};
    }

    const auto last = value.find_last_not_of(" \t\r\n");

    return value.substr(first, last - first + 1);
}

#endif
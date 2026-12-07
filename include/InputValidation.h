#ifndef THEATER_INPUT_VALIDATION_H
#define THEATER_INPUT_VALIDATION_H

#include <algorithm>
#include <cctype>
#include <ranges>
#include <string>
#include <string_view>

inline bool isValidText(
    std::string_view value,
    std::size_t maxLength = 120
) {
    if (value.empty() || value.size() > maxLength) {
        return false;
    }

    if (const bool hasControlCharacter = std::ranges::any_of(
            value,
            [](unsigned char ch) {
                return ch < 32 || ch == 127;
            }
        ); hasControlCharacter) {
        return false;
    }

    return std::ranges::any_of(
        value,
        [](unsigned char ch) {
            return !std::isspace(ch);
        }
    );
}

inline bool isValidPersonName(std::string_view value) {
    if (!isValidText(value, 100)) {
        return false;
    }

    return std::ranges::all_of(
        value,
        [](unsigned char ch) {
            return ch >= 128 ||
                std::isalpha(ch) ||
                std::isspace(ch) ||
                ch == '-' ||
                ch == '\'' ||
                ch == '.';
        }
    );
}

inline std::string trimText(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return {};
    }

    const auto last = value.find_last_not_of(" \t\r\n");

    return std::string(value.substr(first, last - first + 1));
}

#endif
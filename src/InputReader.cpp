#include "../include/InputReader.h"

#include "../include/InputValidation.h"
#include "../include/Logger.h"
#include "../Exceptions/InputClosedException.h"

#include <charconv>
#include <iostream>

namespace InputReader {

namespace {

std::string readTrimmedLine(const std::string& context) {
    std::string line;

    if (!std::getline(std::cin >> std::ws, line)) {
        Logger::error("Поток ввода закрыт или недоступен (" + context + ").");
        throw InputClosedException("Поток ввода закрыт.");
    }

    return trimText(line);
}

bool parseInteger(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    int parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);

    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }

    value = parsed;
    return true;
}

}

bool readInteger(int& value, const std::string& context) {
    const std::string line = readTrimmedLine(context);

    if (parseInteger(line, value)) {
        return true;
    }

    std::cout << "Ошибка ввода. Введите только целое число "
                 "без дополнительных символов.\n";

    Logger::warning(
        "Некорректный ввод числа (" + context + "): «" + line + "».");

    return false;
}

}
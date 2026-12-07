#include "../include/Logger.h"

#include "../Exceptions/CapacityExceededException.h"
#include "../Exceptions/DuplicateHallException.h"
#include "../Exceptions/InputClosedException.h"
#include "../Exceptions/InvalidDataException.h"
#include "../Exceptions/InvalidOperationException.h"
#include "../Exceptions/NotFoundException.h"
#include "../Exceptions/OutOfRangeException.h"

#include <chrono>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <system_error>

namespace {

std::string& currentPath() {
    static std::string value = DataPaths::journal;
    return value;
}

const char* levelName(LogLevel level) {
    switch (level) {
    case LogLevel::Info:    return "INFO";
    case LogLevel::Warning: return "WARNING";
    case LogLevel::Error:   return "ERROR";
    }

    return "INFO";
}

std::string exceptionTypeName(const std::exception& error) {
    if (dynamic_cast<const InvalidDataException*>(&error)) {
        return "InvalidDataException";
    }
    if (dynamic_cast<const DuplicateHallException*>(&error)) {
        return "DuplicateHallException";
    }
    if (dynamic_cast<const CapacityExceededException*>(&error)) {
        return "CapacityExceededException";
    }
    if (dynamic_cast<const NotFoundException*>(&error)) {
        return "NotFoundException";
    }
    if (dynamic_cast<const OutOfRangeException*>(&error)) {
        return "OutOfRangeException";
    }
    if (dynamic_cast<const InvalidOperationException*>(&error)) {
        return "InvalidOperationException";
    }
    if (dynamic_cast<const InputClosedException*>(&error)) {
        return "InputClosedException";
    }

    return "std::exception";
}

std::string toSingleLine(std::string text) {
    for (char& ch : text) {
        if (ch == '\n' || ch == '\r') {
            ch = ' ';
        }
    }

    return text;
}

std::string formatLine(LogLevel level, const std::string& message) {
    return "[" + Logger::timestamp() + "] "
        + levelName(level) + ": " + toSingleLine(message);
}

bool prepareDirectory(const std::string& filePath) {
    std::error_code error;
    const std::filesystem::path parent =
        std::filesystem::path(filePath).parent_path();

    if (!parent.empty()) {
        std::filesystem::create_directories(parent, error);
    }

    return !error;
}

bool appendLine(const std::string& filePath, const std::string& line) {
    if (!prepareDirectory(filePath)) {
        return false;
    }

    std::ofstream output(filePath, std::ios::app);

    if (!output.is_open()) {
        return false;
    }

    output << line << '\n';
    output.flush();

    return output.good();
}

}

std::string Logger::timestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);

    std::tm localTime{};

#ifdef _WIN32
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif

    std::ostringstream result;
    result << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");

    return result.str();
}

const std::string& Logger::path() {
    return currentPath();
}

void Logger::setPath(const std::string& newPath) {
    currentPath() = newPath;
}

void Logger::write(LogLevel level, const std::string& message) {
    if (!appendLine(currentPath(), formatLine(level, message))) {
        std::cerr << "Не удалось записать в журнал "
                  << currentPath() << ": " << message << '\n';
    }
}

void Logger::info(const std::string& message) {
    write(LogLevel::Info, message);
}

void Logger::warning(const std::string& message) {
    write(LogLevel::Warning, message);
}

void Logger::error(const std::string& message) {
    write(LogLevel::Error, message);
}

void Logger::exception(
    const std::string& context,
    const std::exception& error
) {
    write(
        LogLevel::Error,
        context + " [" + exceptionTypeName(error) + "]: " + error.what());
}

bool Logger::readLastLines(
    std::vector<std::string>& lines,
    std::size_t maxLines
) {
    std::ifstream input(currentPath());

    if (!input.is_open()) {
        return false;
    }

    std::deque<std::string> window;
    std::string line;

    while (std::getline(input, line)) {
        window.push_back(line);

        if (window.size() > maxLines) {
            window.pop_front();
        }
    }

    lines.assign(window.begin(), window.end());
    return true;
}
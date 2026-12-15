#include "../include/Logger.h"

#include "../Exceptions/CapacityExceededException.h"
#include "../Exceptions/FileOperationException.h"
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
#include <ios>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>
#include <system_error>

namespace {

std::string& currentPath() {
    static std::string value = DataPaths::journal;
    return value;
}

const char* levelName(LogLevel level) {
    using enum LogLevel;

    switch (level) {
    case Info:
        return "INFO";
    case Warning:
        return "WARNING";
    case Error:
        return "ERROR";
    }

    return "INFO";
}

std::string exceptionTypeName(const std::exception& error) {
    if (dynamic_cast<const std::filesystem::filesystem_error*>(&error)) {
        return "filesystem_error";
    }

    if (dynamic_cast<const std::ios_base::failure*>(&error)) {
        return "ios_base::failure";
    }

    if (dynamic_cast<const InvalidDataException*>(&error)) {
        return "InvalidDataException";
    }

    if (dynamic_cast<const FileOperationException*>(&error)) {
        return "FileOperationException";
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

std::string formatLine(LogLevel level, std::string_view message) {
    return std::format(
        "[{}] {}: {}",
        Logger::timestamp(),
        levelName(level),
        toSingleLine(std::string(message))
    );
}

bool prepareDirectory(const std::filesystem::path& filePath) {
    std::error_code error;

    if (const auto parent = filePath.parent_path(); !parent.empty()) {
        std::filesystem::create_directories(parent, error);
    }

    return !error;
}

bool appendLine(
    const std::filesystem::path& filePath,
    const std::string& line
) {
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

    const std::time_t time =
        std::chrono::system_clock::to_time_t(now);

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

void Logger::setPath(std::string_view newPath) {
    currentPath().assign(newPath);
}

void Logger::write(LogLevel level, const std::string& message) {
    if (!appendLine(
        std::filesystem::path(currentPath()),
        formatLine(level, message)
    )) {
        std::cerr << std::format(
            "Не удалось записать в журнал {}: {}\n",
            currentPath(),
            message
        );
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
    std::string_view context,
    const std::exception& error
) {
    write(
        LogLevel::Error,
        std::format(
            "{} [{}]: {}",
            context,
            exceptionTypeName(error),
            error.what()
        )
    );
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

    if (input.bad()) {
        return false;
    }

    lines.assign(window.begin(), window.end());
    return true;
}
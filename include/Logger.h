#ifndef THEATER_LOGGER_H
#define THEATER_LOGGER_H

#include "DataPaths.h"

#include <cstddef>
#include <exception>
#include <string>
#include <vector>

enum class LogLevel {
    Info,
    Warning,
    Error
};

class Logger {
public:
    static void info(const std::string& message);
    static void warning(const std::string& message);
    static void error(const std::string& message);
    static void exception(
        const std::string& context,
        const std::exception& error
    );

    static void write(LogLevel level, const std::string& message);
    static bool readLastLines(
        std::vector<std::string>& lines,
        std::size_t maxLines
    );

    static std::string timestamp();
    static const std::string& path();
    static void setPath(const std::string& newPath);
};

#endif
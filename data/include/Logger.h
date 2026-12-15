#ifndef THEATER_LOGGER_H
#define THEATER_LOGGER_H

#include "DataPaths.h"

#include <cstddef>
#include <exception>
#include <string>
#include <string_view>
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
    std::string_view context,
    const std::exception& error
);

static void write(LogLevel level, const std::string& message);

static bool readLastLines(
    std::vector<std::string>& lines,
    std::size_t maxLines
);

static std::string timestamp();
static const std::string& path();
static void setPath(std::string_view newPath);
};

#endif
#include <tesract/core/logger.hpp>

#include <ostream>

namespace tesract::core {

namespace {

std::string_view label(LogLevel level) noexcept
{
    switch (level) {
    case LogLevel::info:
        return "info";
    case LogLevel::warning:
        return "warning";
    case LogLevel::error:
        return "error";
    }
    return "unknown";
}

} // namespace

Logger::Logger(std::ostream& output) noexcept : output_(output)
{
}

void Logger::log(LogLevel level, std::string_view message) const
{
    output_ << '[' << label(level) << "] " << message << '\n';
}

} // namespace tesract::core

#pragma once

#include <iosfwd>
#include <string_view>

namespace tesract::core {

enum class LogLevel {
    info,
    warning,
    error,
};

class Logger {
public:
    explicit Logger(std::ostream& output) noexcept;

    void log(LogLevel level, std::string_view message) const;

private:
    std::ostream& output_;
};

} // namespace tesract::core

#pragma once

#include <cstdlib>
#include <iostream>
#include <source_location>
#include <string_view>

inline void check(bool condition, std::string_view description,
    std::source_location location = std::source_location::current())
{
    if (!condition) {
        std::cerr << location.file_name() << ':' << location.line() << ": "
                  << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

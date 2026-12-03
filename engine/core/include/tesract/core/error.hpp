#pragma once

#include <string>
#include <variant>

namespace tesract::core {

enum class ErrorCode {
    invalid_argument,
    non_finite_input,
    non_finite_result,
    not_bracketed,
    zero_derivative,
    non_convergence,
    io_error,
};

struct Error {
    ErrorCode code;
    std::string message;
};

template <typename Value>
using Result = std::variant<Value, Error>;

using Status = Result<std::monostate>;

} // namespace tesract::core

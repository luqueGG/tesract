#include "check.hpp"

#include <tesract/core/error.hpp>
#include <tesract/core/event.hpp>
#include <tesract/core/id.hpp>
#include <tesract/core/logger.hpp>

#include <sstream>
#include <type_traits>

int main()
{
    using namespace tesract::core;

    static_assert(!std::is_same_v<NodeId, BodyId>);
    static_assert(!NodeId{}.valid());
    static_assert(NodeId{42}.valid());
    static_assert(NodeId{42} != NodeId{43});

    const Event<NodeId> event{0.25, NodeId{42}};
    check(event.simulation_time == 0.25 && event.payload == NodeId{42},
        "Event preserves its simulation time and payload");

    const Result<double> failure = Error{ErrorCode::invalid_argument, "Invalid timestep"};
    const auto* error = std::get_if<Error>(&failure);
    check(error != nullptr && error->code == ErrorCode::invalid_argument,
        "Failure retains its error code");

    std::ostringstream output;
    const Logger logger(output);
    logger.log(LogLevel::info, "Starting");
    logger.log(LogLevel::warning, "Paused");
    logger.log(LogLevel::error, error->message);
    check(output.str() == "[info] Starting\n[warning] Paused\n[error] Invalid timestep\n",
        "The logger writes each level and diagnostic to the supplied stream");
}

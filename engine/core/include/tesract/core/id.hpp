#pragma once

#include <cstdint>

namespace tesract::core {

template <typename Tag>
struct Id {
    std::uint64_t value = 0;

    [[nodiscard]] constexpr bool valid() const noexcept
    {
        return value != 0;
    }

    constexpr bool operator==(const Id&) const noexcept = default;
};

struct NodeTag;
struct BodyTag;

using NodeId = Id<NodeTag>;
using BodyId = Id<BodyTag>;

} // namespace tesract::core

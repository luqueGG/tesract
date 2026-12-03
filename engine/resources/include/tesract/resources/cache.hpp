#pragma once

#include <tesract/core/error.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace tesract::resources {

using Resource = std::shared_ptr<const std::string>;

class ResourceCache {
public:
    [[nodiscard]] core::Result<Resource> load(const std::filesystem::path& path);
    [[nodiscard]] core::Status release(const std::filesystem::path& path);
    void clear() noexcept { entries_.clear(); }

private:
    std::map<std::filesystem::path, Resource> entries_;
};

} // namespace tesract::resources

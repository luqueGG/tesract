#include <tesract/resources/cache.hpp>

#include <tesract/platform/files.hpp>

#include <utility>

namespace tesract::resources {

core::Result<Resource> ResourceCache::load(const std::filesystem::path& path)
{
    auto resolved = platform::resource_path(path);
    if (const auto* error = std::get_if<core::Error>(&resolved)) {
        return *error;
    }
    auto key = std::get<std::filesystem::path>(std::move(resolved));
    if (const auto found = entries_.find(key); found != entries_.end()) {
        return found->second;
    }
    auto contents = platform::read_file(key);
    if (const auto* error = std::get_if<core::Error>(&contents)) {
        return *error;
    }
    auto handle = std::make_shared<const std::string>(std::get<std::string>(std::move(contents)));
    entries_.emplace(std::move(key), handle);
    return handle;
}

core::Status ResourceCache::release(const std::filesystem::path& path)
{
    const auto resolved = platform::resource_path(path);
    if (const auto* error = std::get_if<core::Error>(&resolved)) {
        return *error;
    }
    entries_.erase(std::get<std::filesystem::path>(resolved));
    return std::monostate{};
}

} // namespace tesract::resources

#pragma once

#include <tesract/core/error.hpp>

#include <filesystem>
#include <string>

namespace tesract::platform {

[[nodiscard]] core::Result<std::filesystem::path> resource_path(const std::filesystem::path& path);
[[nodiscard]] core::Result<std::string> read_file(const std::filesystem::path& path);

} // namespace tesract::platform

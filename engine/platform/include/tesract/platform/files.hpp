#pragma once

#include <tesract/core/error.hpp>

#include <filesystem>
#include <string>
#include <string_view>

namespace tesract::platform {

[[nodiscard]] core::Result<std::filesystem::path> resource_path(const std::filesystem::path& path);
[[nodiscard]] core::Result<std::string> read_file(const std::filesystem::path& path);

[[nodiscard]] core::Status replace_file(const std::filesystem::path& path, std::string_view contents);

} // namespace tesract::platform

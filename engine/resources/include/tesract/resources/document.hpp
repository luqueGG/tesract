#pragma once

#include <tesract/core/error.hpp>

#include <filesystem>
#include <string_view>

namespace tesract::resources {

[[nodiscard]] core::Result<std::string> load_document(const std::filesystem::path& path);
[[nodiscard]] core::Status save_document(const std::filesystem::path& path, std::string_view text);

} // namespace tesract::resources

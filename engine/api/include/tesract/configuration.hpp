#pragma once

#include <tesract/simulation.hpp>

#include <filesystem>

namespace tesract {

[[nodiscard]] core::Status save_configuration(const std::filesystem::path& path, const SimulationConfig& config);
[[nodiscard]] core::Result<SimulationConfig> load_configuration(const std::filesystem::path& path);

} // namespace tesract

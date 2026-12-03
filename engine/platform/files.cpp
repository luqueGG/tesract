#include <tesract/platform/files.hpp>

#include <array>
#include <chrono>
#include <fstream>

namespace tesract::platform {

core::Result<std::filesystem::path> resource_path(const std::filesystem::path& path)
{
    if (path.empty()) {
        return core::Error{core::ErrorCode::invalid_argument, "Resource path is empty"};
    }
    std::error_code error;
    auto canonical = std::filesystem::weakly_canonical(path, error);
    if (error) {
        return core::Error{core::ErrorCode::io_error, "Resolve resource path: " + error.message()};
    }
    return canonical;
}

core::Result<std::string> read_file(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return core::Error{core::ErrorCode::io_error, "Open resource file for reading"};
    }
    std::string contents;
    std::array<char, 8192> buffer;
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        contents.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        return core::Error{core::ErrorCode::io_error, "Read resource file"};
    }
    return contents;
}

core::Status replace_file(const std::filesystem::path& path, std::string_view contents)
{
    if (!path.has_filename()) {
        return core::Error{core::ErrorCode::invalid_argument, "Output path must name a file"};
    }
    struct Temporary {
        std::filesystem::path directory;
        ~Temporary()
        {
            if (!directory.empty()) {
                std::error_code error;
                std::filesystem::remove_all(directory, error);
            }
        }
    } temporary;

    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int attempt = 0; attempt < 64; ++attempt) {
        const auto name = ".tesract-write-" + std::to_string(tick) + "-" + std::to_string(attempt);
        const auto candidate = path.parent_path() / name;
        std::error_code error;
        if (std::filesystem::create_directory(candidate, error)) {
            temporary.directory = candidate;
            break;
        }
        if (error && error != std::errc::file_exists) {
            return core::Error{core::ErrorCode::io_error, "Create temporary output: " + error.message()};
        }
    }
    if (temporary.directory.empty()) {
        return core::Error{core::ErrorCode::io_error, "Create a unique temporary output"};
    }
    const auto staging = temporary.directory / "data";
    std::ofstream output(staging, std::ios::binary);
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.close();
    if (!output) {
        return core::Error{core::ErrorCode::io_error, "Write temporary output"};
    }

    std::error_code error;
    std::filesystem::rename(staging, path, error);
    if (error) {
        return core::Error{core::ErrorCode::io_error, "Replace output: " + error.message()};
    }
    return std::monostate{};
}

} // namespace tesract::platform

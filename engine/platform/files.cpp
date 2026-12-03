#include <tesract/platform/files.hpp>

#include <array>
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

} // namespace tesract::platform

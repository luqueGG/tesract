#include <tesract/resources/document.hpp>

#include <tesract/platform/files.hpp>

namespace tesract::resources {

core::Result<std::string> load_document(const std::filesystem::path& path)
{
    return platform::read_file(path);
}

core::Status save_document(const std::filesystem::path& path, std::string_view text)
{
    return platform::replace_file(path, text);
}

} // namespace tesract::resources

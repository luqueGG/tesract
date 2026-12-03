#include "../check.hpp"
#include "../temp_directory.hpp"

#include <tesract/resources/cache.hpp>

#include <fstream>

int main()
{
    using namespace tesract;
    TempDirectory directory;
    const auto path = directory.path / "resource.bin";
    resources::ResourceCache cache;
    check(std::get<core::Error>(cache.load(path)).code == core::ErrorCode::io_error, "Missing resource is reported");
    {
        std::ofstream file(path, std::ios::binary);
        const char bytes[]{'a', '\0', 'b'};
        file.write(bytes, sizeof(bytes));
    }
    const auto first = std::get<resources::Resource>(cache.load(path));
    const auto alias = std::get<resources::Resource>(cache.load(directory.path / "." / "resource.bin"));
    check(first == alias && first->size() == 3 && (*first)[1] == '\0',
        "Canonical aliases share the same immutable byte resource");
    std::ofstream(path, std::ios::binary) << "updated";
    check(std::get<resources::Resource>(cache.load(path)) == first, "Cached contents are stable");
    check(std::holds_alternative<std::monostate>(cache.release(path)), "Release the cache entry");
    const auto second = std::get<resources::Resource>(cache.load(path));
    check(*second == "updated" && first->size() == 3, "Reload sees new bytes while existing handles stay valid");
    cache.clear();
    check(std::get<resources::Resource>(cache.load(path)) != second, "Clear releases all cache ownership");
}

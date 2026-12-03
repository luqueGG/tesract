#pragma once

#include <tesract/platform/window.hpp>

#include <memory>

namespace tesract::gui {

class Application {
public:
    explicit Application(platform::Resolution resolution, bool hidden = false);
    ~Application();

    [[nodiscard]] bool poll();
    void frame(double elapsed_seconds);

private:
    class Implementation;
    std::unique_ptr<Implementation> impl_;
};

} // namespace tesract::gui

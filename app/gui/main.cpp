#include "application.hpp"

#include <SDL3/SDL_main.h>

#include <charconv>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

int dimension(std::string_view argument)
{
    int value = 0;
    const auto [end, error] = std::from_chars(argument.data(), argument.data() + argument.size(), value);
    if (error != std::errc{} || end != argument.data() + argument.size() || value <= 0) {
        throw std::invalid_argument("Resolution dimensions must be positive integers");
    }
    return value;
}

} // namespace

int main(int argc, char* argv[])
{
    try {
        tesract::platform::Resolution resolution;
        for (int i = 1; i < argc; ++i) {
            const std::string_view option{argv[i]};
            if (option == "--help") {
                std::cout << "Usage: tesract_gui [--width PIXELS] [--height PIXELS]\n";
                return 0;
            }
            if ((option != "--width" && option != "--height") || i + 1 == argc) {
                throw std::invalid_argument("Use --width PIXELS, --height PIXELS or --help");
            }
            const int value = dimension(argv[++i]);
            if (option == "--width") {
                resolution.width = value;
            } else {
                resolution.height = value;
            }
        }

        tesract::gui::Application application(resolution);
        auto last_frame = std::chrono::steady_clock::now();
        while (application.poll()) {
            const auto now = std::chrono::steady_clock::now();
            application.frame(std::chrono::duration<double>(now - last_frame).count());
            last_frame = now;
            SDL_Delay(1);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TescRacT: " << error.what() << '\n';
        return 1;
    }
}

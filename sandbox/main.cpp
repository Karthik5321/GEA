// Runs the engine with any window library and graphics API, chosen on the command line.
#include "gea/renderer.hpp"
#include "gea/window.hpp"

#include <charconv>
#include <chrono>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct Options {
    gea::WindowBackend window = gea::availableWindowBackends().front();
    gea::GraphicsApi gfx = gea::availableGraphicsApis().front();
    long frames = 0; // 0: until the window is closed
    bool help = false;
};

void printHelp() {
    std::cout << "Usage: sandbox [--window NAME] [--gfx NAME] [--frames N]\n  --window ";
    for (auto backend : gea::availableWindowBackends())
        std::cout << ' ' << toString(backend);
    std::cout << "\n  --gfx    ";
    for (auto api : gea::availableGraphicsApis())
        std::cout << ' ' << toString(api);
    std::cout << "\n  --frames  stop after N frames (default: run until closed)\n";
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view flag = argv[i];
        if (flag == "--help" || flag == "-h") {
            options.help = true;
            return options;
        }
        if (flag != "--window" && flag != "--gfx" && flag != "--frames")
            throw std::runtime_error("unknown option: " + std::string(flag));
        if (++i == argc)
            throw std::runtime_error(std::string(flag) + " needs a value");

        const std::string_view value = argv[i];
        const auto invalid = [&] {
            return std::runtime_error("invalid value for " + std::string(flag) + ": " +
                                      std::string(value));
        };
        if (flag == "--window") {
            const auto backend = gea::parseWindowBackend(value);
            if (!backend)
                throw invalid();
            options.window = *backend;
        } else if (flag == "--gfx") {
            const auto api = gea::parseGraphicsApi(value);
            if (!api)
                throw invalid();
            options.gfx = *api;
        } else {
            const char* end = value.data() + value.size();
            const auto [parsed, error] = std::from_chars(value.data(), end, options.frames);
            if (error != std::errc{} || parsed != end || options.frames <= 0)
                throw invalid();
        }
    }
    return options;
}

void run(const Options& options) {
    gea::WindowDesc desc;
    desc.title = "GEA - " + std::string(toString(options.window)) + " + " +
                 std::string(toString(options.gfx));
    desc.api = options.gfx;
    const auto window = gea::createWindow(options.window, desc);
    const auto renderer = gea::createRenderer(options.gfx, *window);

    const auto start = std::chrono::steady_clock::now();
    for (long frame = 0; !window->shouldClose(); ++frame) {
        if (options.frames > 0 && frame == options.frames)
            break;
        window->pollEvents();
        const std::chrono::duration<float> time = std::chrono::steady_clock::now() - start;
        const float pulse = 0.5f + 0.5f * std::sin(time.count());
        renderer->drawFrame({0.1f, 0.2f + 0.3f * pulse, 0.5f});
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.help)
            printHelp();
        else
            run(options);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}

#include "fractal.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    fractal::Config config;
    config.width = 8;
    config.height = 6;
    config.max_iterations = 100;

    assert(fractal::escape_iterations(0.0, 0.0, config) == 100);
    assert(fractal::escape_iterations(2.0, 2.0, config) < 100);

    std::vector<std::uint8_t> pixels(config.width * config.height * 3, 255);
    fractal::render_rows(pixels, config, 0, config.height);
    assert(pixels.size() == 144);

    std::vector<std::uint8_t> static_pixels(pixels.size());
    std::vector<std::uint8_t> dynamic_pixels(pixels.size());
    std::vector<std::uint8_t> block_pixels(pixels.size());
    fractal::render_openmp(static_pixels, config, fractal::Schedule::Static, 2, 1);
    fractal::render_openmp(dynamic_pixels, config, fractal::Schedule::Dynamic, 2, 1);
    fractal::render_rows_into(block_pixels.data(), config, 0, config.height);
    assert(static_pixels == pixels);
    assert(dynamic_pixels == pixels);
    assert(block_pixels == pixels);
    return 0;
}

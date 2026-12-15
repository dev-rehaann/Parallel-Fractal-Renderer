#include "fractal.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fractal {
namespace {

void colour_pixel(std::uint8_t* pixel, int iterations, int maximum) {
    if (iterations == maximum) {
        pixel[0] = pixel[1] = pixel[2] = 0;
        return;
    }

    const double t = static_cast<double>(iterations) / maximum;
    pixel[0] = static_cast<std::uint8_t>(9.0 * (1.0 - t) * t * t * t * 255.0);
    pixel[1] = static_cast<std::uint8_t>(15.0 * (1.0 - t) * (1.0 - t) * t * t * 255.0);
    pixel[2] = static_cast<std::uint8_t>(8.5 * (1.0 - t) * (1.0 - t) * (1.0 - t) * t * 255.0);
}

}  // namespace

int escape_iterations(double x, double y, const Config& config) {
    double z_real = config.type == Type::Mandelbrot ? 0.0 : x;
    double z_imag = config.type == Type::Mandelbrot ? 0.0 : y;
    const double c_real = config.type == Type::Mandelbrot ? x : config.julia_real;
    const double c_imag = config.type == Type::Mandelbrot ? y : config.julia_imag;

    int iteration = 0;
    while (z_real * z_real + z_imag * z_imag <= 4.0 &&
           iteration < config.max_iterations) {
        const double next_real = z_real * z_real - z_imag * z_imag + c_real;
        z_imag = 2.0 * z_real * z_imag + c_imag;
        z_real = next_real;
        ++iteration;
    }
    return iteration;
}

void render_rows(std::vector<std::uint8_t>& pixels, const Config& config,
                 int first_row, int row_count) {
    const auto offset = static_cast<std::size_t>(first_row) * config.width * 3;
    render_rows_into(pixels.data() + offset, config, first_row, row_count);
}

void render_rows_into(std::uint8_t* destination, const Config& config,
                      int first_row, int row_count) {
    const int last_row = std::min(first_row + row_count, config.height);
    for (int row = first_row; row < last_row; ++row) {
        const double y = -1.5 + 3.0 * row / (config.height - 1);
        for (int column = 0; column < config.width; ++column) {
            const double x_min = config.type == Type::Mandelbrot ? -2.0 : -1.5;
            const double x_max = config.type == Type::Mandelbrot ? 1.0 : 1.5;
            const double x = x_min + (x_max - x_min) * column / (config.width - 1);
            const int iterations = escape_iterations(x, y, config);
            const auto offset = static_cast<std::size_t>(
                ((row - first_row) * config.width + column) * 3);
            colour_pixel(destination + offset, iterations, config.max_iterations);
        }
    }
}

void write_ppm(const std::string& path, const std::vector<std::uint8_t>& pixels,
               int width, int height) {
    const std::filesystem::path output(path);
    if (output.has_parent_path()) {
        std::filesystem::create_directories(output.parent_path());
    }
    std::ofstream file(output, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not open output file: " + path);
    }
    file << "P6\n" << width << ' ' << height << "\n255\n";
    file.write(reinterpret_cast<const char*>(pixels.data()),
               static_cast<std::streamsize>(pixels.size()));
}

}  // namespace fractal

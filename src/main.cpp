#include "fractal.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_help() {
    std::cout << "Usage: fractal_renderer [options]\n"
              << "  --fractal mandelbrot|julia\n"
              << "  --mode sequential|openmp-static|openmp-dynamic\n"
              << "  --threads N --chunk N\n"
              << "  --width N --height N --max-iter N\n"
              << "  --julia-real X --julia-imag Y\n"
              << "  --output FILE.ppm\n";
}

int integer_at_least(const std::string& value, const std::string& option,
                     int minimum) {
    const int parsed = std::stoi(value);
    if (parsed < minimum) {
        throw std::invalid_argument(option + " must be at least " +
                                    std::to_string(minimum));
    }
    return parsed;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        fractal::Config config;
        std::string mode = "sequential";
        int threads = fractal::openmp_max_threads();
        int chunk_size = 1;
        std::string output = "out/fractal.ppm";

        for (int index = 1; index < argc; ++index) {
            const std::string option = argv[index];
            if (option == "--help") {
                print_help();
                return 0;
            }
            if (index + 1 >= argc) {
                throw std::invalid_argument("Missing value for " + option);
            }
            const std::string value = argv[++index];
            if (option == "--fractal") {
                if (value == "mandelbrot") config.type = fractal::Type::Mandelbrot;
                else if (value == "julia") config.type = fractal::Type::Julia;
                else throw std::invalid_argument("Unknown fractal: " + value);
            } else if (option == "--mode") {
                if (value != "sequential" && value != "openmp-static" &&
                    value != "openmp-dynamic") {
                    throw std::invalid_argument("Unknown mode: " + value);
                }
                mode = value;
            } else if (option == "--width") {
                config.width = integer_at_least(value, option, 2);
            } else if (option == "--height") {
                config.height = integer_at_least(value, option, 2);
            } else if (option == "--max-iter") {
                config.max_iterations = integer_at_least(value, option, 1);
            } else if (option == "--threads") {
                threads = integer_at_least(value, option, 1);
            } else if (option == "--chunk") {
                chunk_size = integer_at_least(value, option, 1);
            } else if (option == "--julia-real") {
                config.julia_real = std::stod(value);
            } else if (option == "--julia-imag") {
                config.julia_imag = std::stod(value);
            } else if (option == "--output") {
                output = value;
            } else {
                throw std::invalid_argument("Unknown option: " + option);
            }
        }

        std::vector<std::uint8_t> pixels(
            static_cast<std::size_t>(config.width) * config.height * 3);
        const auto start = std::chrono::steady_clock::now();
        if (mode == "sequential") {
            fractal::render_rows(pixels, config, 0, config.height);
        } else {
            const auto schedule = mode == "openmp-static"
                                      ? fractal::Schedule::Static
                                      : fractal::Schedule::Dynamic;
            fractal::render_openmp(pixels, config, schedule, threads, chunk_size);
        }
        const auto end = std::chrono::steady_clock::now();
        fractal::write_ppm(output, pixels, config.width, config.height);
        const std::chrono::duration<double> elapsed = end - start;
        std::cout << "mode=" << mode << " width=" << config.width
                  << " height=" << config.height
                  << " max_iterations=" << config.max_iterations
                  << " threads=" << (mode == "sequential" ? 1 : threads)
                  << " chunk=" << chunk_size
                  << " seconds=" << elapsed.count()
                  << " output=" << output << '\n';
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}


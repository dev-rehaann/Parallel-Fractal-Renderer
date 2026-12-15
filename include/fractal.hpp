#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fractal {

enum class Type { Mandelbrot, Julia };
enum class Schedule { Static, Dynamic };

struct Config {
    int width = 1200;
    int height = 800;
    int max_iterations = 1000;
    Type type = Type::Mandelbrot;
    double julia_real = -0.8;
    double julia_imag = 0.156;
};

int escape_iterations(double x, double y, const Config& config);
void render_rows(std::vector<std::uint8_t>& pixels, const Config& config,
                 int first_row, int row_count);
void render_rows_into(std::uint8_t* destination, const Config& config,
                      int first_row, int row_count);
void render_openmp(std::vector<std::uint8_t>& pixels, const Config& config,
                   Schedule schedule, int threads, int chunk_size);
int openmp_max_threads();
void write_ppm(const std::string& path, const std::vector<std::uint8_t>& pixels,
               int width, int height);

}  // namespace fractal

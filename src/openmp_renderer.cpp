#include "fractal.hpp"

#include <omp.h>

namespace fractal {

void render_openmp(std::vector<std::uint8_t>& pixels, const Config& config,
                   Schedule schedule, int threads, int chunk_size) {
    omp_set_num_threads(threads);
    if (schedule == Schedule::Static) {
#pragma omp parallel for schedule(static)
        for (int row = 0; row < config.height; ++row) {
            render_rows(pixels, config, row, 1);
        }
    } else {
#pragma omp parallel for schedule(dynamic, chunk_size)
        for (int row = 0; row < config.height; ++row) {
            render_rows(pixels, config, row, 1);
        }
    }
}

int openmp_max_threads() {
    return omp_get_max_threads();
}

}  // namespace fractal

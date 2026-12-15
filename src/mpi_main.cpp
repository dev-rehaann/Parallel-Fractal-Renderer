#include "fractal.hpp"

#include <mpi.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int work_tag = 1;
constexpr int stop_tag = 2;
constexpr int result_header_tag = 3;
constexpr int result_pixels_tag = 4;

struct Options {
    fractal::Config config;
    int chunk_size = 4;
    std::string output = "out/fractal-mpi.ppm";
};

int integer_at_least(const std::string& value, const std::string& option,
                     int minimum) {
    const int parsed = std::stoi(value);
    if (parsed < minimum) {
        throw std::invalid_argument(option + " must be at least " +
                                    std::to_string(minimum));
    }
    return parsed;
}

Options parse_options(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--help") {
            throw std::invalid_argument(
                "Usage: fractal_mpi [--fractal mandelbrot|julia] [--width N] "
                "[--height N] [--max-iter N] [--chunk N] [--output FILE.ppm]");
        }
        if (index + 1 >= argc) {
            throw std::invalid_argument("Missing value for " + option);
        }
        const std::string value = argv[++index];
        if (option == "--fractal") {
            if (value == "mandelbrot") options.config.type = fractal::Type::Mandelbrot;
            else if (value == "julia") options.config.type = fractal::Type::Julia;
            else throw std::invalid_argument("Unknown fractal: " + value);
        } else if (option == "--width") {
            options.config.width = integer_at_least(value, option, 2);
        } else if (option == "--height") {
            options.config.height = integer_at_least(value, option, 2);
        } else if (option == "--max-iter") {
            options.config.max_iterations = integer_at_least(value, option, 1);
        } else if (option == "--chunk") {
            options.chunk_size = integer_at_least(value, option, 1);
        } else if (option == "--julia-real") {
            options.config.julia_real = std::stod(value);
        } else if (option == "--julia-imag") {
            options.config.julia_imag = std::stod(value);
        } else if (option == "--output") {
            options.output = value;
        } else {
            throw std::invalid_argument("Unknown option: " + option);
        }
    }
    return options;
}

void send_work(int worker, int& next_row, const Options& options) {
    const int count = std::min(options.chunk_size,
                               options.config.height - next_row);
    const int work[2] = {next_row, count};
    MPI_Send(work, 2, MPI_INT, worker, work_tag, MPI_COMM_WORLD);
    next_row += count;
}

void run_master(const Options& options, int process_count) {
    std::vector<std::uint8_t> pixels(
        static_cast<std::size_t>(options.config.width) *
        options.config.height * 3);
    int next_row = 0;
    int active_workers = 0;

    const double start = MPI_Wtime();
    for (int worker = 1; worker < process_count; ++worker) {
        if (next_row < options.config.height) {
            send_work(worker, next_row, options);
            ++active_workers;
        } else {
            MPI_Send(nullptr, 0, MPI_INT, worker, stop_tag, MPI_COMM_WORLD);
        }
    }

    while (active_workers > 0) {
        int result[2];
        MPI_Status status;
        MPI_Recv(result, 2, MPI_INT, MPI_ANY_SOURCE, result_header_tag,
                 MPI_COMM_WORLD, &status);
        const int byte_count = result[1] * options.config.width * 3;
        const auto offset = static_cast<std::size_t>(result[0]) *
                            options.config.width * 3;
        MPI_Recv(pixels.data() + offset, byte_count, MPI_UNSIGNED_CHAR,
                 status.MPI_SOURCE, result_pixels_tag, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);

        if (next_row < options.config.height) {
            send_work(status.MPI_SOURCE, next_row, options);
        } else {
            MPI_Send(nullptr, 0, MPI_INT, status.MPI_SOURCE, stop_tag,
                     MPI_COMM_WORLD);
            --active_workers;
        }
    }

    const double elapsed = MPI_Wtime() - start;
    fractal::write_ppm(options.output, pixels, options.config.width,
                       options.config.height);
    std::cout << "mode=mpi-dynamic width=" << options.config.width
              << " height=" << options.config.height
              << " max_iterations=" << options.config.max_iterations
              << " processes=" << process_count
              << " workers=" << process_count - 1
              << " chunk=" << options.chunk_size
              << " seconds=" << elapsed
              << " output=" << options.output << '\n';
}

void run_worker(const Options& options) {
    while (true) {
        int work[2];
        MPI_Status status;
        MPI_Recv(work, 2, MPI_INT, 0, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        if (status.MPI_TAG == stop_tag) {
            return;
        }

        const int byte_count = work[1] * options.config.width * 3;
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(byte_count));
        fractal::render_rows_into(pixels.data(), options.config, work[0], work[1]);
        MPI_Send(work, 2, MPI_INT, 0, result_header_tag, MPI_COMM_WORLD);
        MPI_Send(pixels.data(), byte_count, MPI_UNSIGNED_CHAR, 0,
                 result_pixels_tag, MPI_COMM_WORLD);
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    int rank = 0;
    int process_count = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    try {
        const Options options = parse_options(argc, argv);
        if (process_count < 2) {
            throw std::runtime_error("MPI mode requires at least 2 processes");
        }
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == 0) run_master(options, process_count);
        else run_worker(options);
    } catch (const std::exception& error) {
        if (rank == 0) std::cerr << "error: " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }

    MPI_Finalize();
    return 0;
}

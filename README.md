# Parallel Fractal Renderer

A high-performance Mandelbrot and Julia set renderer using OpenMP and MPI. The
project compares static and dynamic scheduling to show how load balancing
affects parallel speedup and efficiency.

## Progress

- Sequential Mandelbrot and Julia rendering ✅
- OpenMP static and dynamic row scheduling ✅
- MPI master-worker row-block scheduling ✅
- Reproducible benchmarks and speedup graphs ✅

## Build

```bash
cmake -S . -B build
cmake --build build --config Release
```

The project requires a C++17 compiler with OpenMP support. CMake also builds
`fractal_mpi` when it finds an MPI C++ implementation such as Open MPI or MPICH.

## Sequential usage

```bash
./build/fractal_renderer --fractal mandelbrot --width 1920 --height 1080 \
  --max-iter 1000 --output out/mandelbrot.ppm

./build/fractal_renderer --fractal julia --julia-real -0.8 \
  --julia-imag 0.156 --output out/julia.ppm
```

The renderer writes binary PPM images and prints a machine-readable timing line
for later benchmark scripts.

## OpenMP usage

```bash
./build/fractal_renderer --mode openmp-static --threads 8 --chunk 1
./build/fractal_renderer --mode openmp-dynamic --threads 8 --chunk 1
```

Static scheduling assigns one contiguous row range to each thread. Dynamic
scheduling lets threads request new row chunks as they finish, reducing idle
time when rows near the center of the fractal require more iterations.

## MPI usage

```bash
mpiexec -n 5 ./build/fractal_mpi --width 1920 --height 1080 \
  --max-iter 1000 --chunk 4 --output out/mandelbrot-mpi.ppm
```

Rank 0 is the coordinator and the remaining processes are workers. It sends a
row block to each worker, receives completed pixels from whichever worker
finishes first, and immediately assigns that worker the next block.

## Benchmark and graph

OpenMP only:

```bash
python scripts/benchmark.py --renderer ./build/fractal_renderer \
  --cores 1,2,4,8 --repeats 3
```

OpenMP and MPI:

```bash
python scripts/benchmark.py --renderer ./build/fractal_renderer \
  --mpi-renderer ./build/fractal_mpi --cores 1,2,4,8 --repeats 3
```

The script writes raw measurements, speedup, and efficiency to
`out/benchmark.csv`, then creates `out/speedup.svg` without third-party Python
packages. See [the experiment and report guide](docs/REPORT_GUIDE.md) for the
methodology and the load-balancing explanation.

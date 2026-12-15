# Parallel Fractal Renderer

A high-performance Mandelbrot and Julia set renderer using OpenMP and MPI. The
project compares static and dynamic scheduling to show how load balancing
affects parallel speedup and efficiency.

## Progress

- Sequential Mandelbrot and Julia rendering ✅
- OpenMP static and dynamic row scheduling
- MPI master-worker row-block scheduling
- Reproducible benchmarks and speedup graphs

## Build

```bash
cmake -S . -B build
cmake --build build --config Release
```

The project requires a C++17 compiler. OpenMP and MPI support will be added in
their respective milestones.

## Sequential usage

```bash
./build/fractal_renderer --fractal mandelbrot --width 1920 --height 1080 \
  --max-iter 1000 --output out/mandelbrot.ppm

./build/fractal_renderer --fractal julia --julia-real -0.8 \
  --julia-imag 0.156 --output out/julia.ppm
```

The renderer writes binary PPM images and prints a machine-readable timing line
for later benchmark scripts.

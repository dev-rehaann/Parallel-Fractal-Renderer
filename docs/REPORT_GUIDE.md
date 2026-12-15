# Experiment and report guide

## Question

How does dynamic scheduling affect the speedup and efficiency of Mandelbrot or
Julia rendering compared with a naive contiguous static row split?

## Method

1. Use the same fractal, resolution, iteration limit, compiler flags, and
   machine for every measurement.
2. Measure the sequential baseline and each parallel configuration at least
   three times.
3. Test 1, 2, 4, and 8 workers, stopping at the machine's physical core count.
4. Report the median or arithmetic mean and disclose which one was used.
5. Keep image writing outside the timed region, as the renderer does.

The benchmark calculates:

- Speedup: `S(p) = T(1) / T(p)`
- Efficiency: `E(p) = S(p) / p`

For MPI, rank 0 coordinates work and is not counted as a rendering worker. A
test with four workers therefore launches five MPI processes.

## Expected explanation

Pixels that escape quickly need only a few loop iterations. Pixels inside or
near the fractal boundary can reach the iteration limit. With a contiguous
static row split, threads assigned central rows remain busy while threads
assigned mostly empty outer rows become idle. Dynamic scheduling trades a small
queueing overhead for better balance by assigning another row block whenever a
worker finishes. Very small chunks balance better but add more scheduling and
MPI communication overhead, so chunk size should also be discussed.

## Suggested figures

- Speedup versus worker count, including the ideal `S(p) = p` line
- Efficiency versus worker count
- Static versus dynamic execution time at the largest resolution
- One rendered Mandelbrot image and one Julia image

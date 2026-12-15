#!/usr/bin/env python3
"""Run repeatable fractal benchmarks and create CSV and SVG results."""

import argparse
import csv
import statistics
import subprocess
from collections import defaultdict
from pathlib import Path


def parse_seconds(output):
    fields = dict(token.split("=", 1) for token in output.split() if "=" in token)
    if "seconds" not in fields:
        raise ValueError(f"Renderer output has no timing field: {output}")
    return float(fields["seconds"])


def run(command):
    completed = subprocess.run(command, check=True, text=True, capture_output=True)
    print(completed.stdout.strip())
    return parse_seconds(completed.stdout)


def make_svg(summaries):
    width, height = 900, 520
    left, right, top, bottom = 75, 25, 35, 65
    plot_width = width - left - right
    plot_height = height - top - bottom
    workers = sorted({row["workers"] for row in summaries})
    maximum = max(max(row["speedup"] for row in summaries), max(workers), 1) * 1.1
    x_min, x_max = min(workers), max(workers)

    def x(value):
        return left + (value - x_min) * plot_width / max(x_max - x_min, 1)

    def y(value):
        return top + plot_height - value * plot_height / maximum

    colours = {"openmp-static": "#e76f51", "openmp-dynamic": "#2a9d8f",
               "mpi-dynamic": "#6c63ff"}
    lines = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="white"/>',
        '<text x="450" y="24" text-anchor="middle" font-family="sans-serif" font-size="18">Parallel Fractal Renderer Speedup</text>',
        f'<line x1="{left}" y1="{top}" x2="{left}" y2="{top + plot_height}" stroke="#333"/>',
        f'<line x1="{left}" y1="{top + plot_height}" x2="{left + plot_width}" y2="{top + plot_height}" stroke="#333"/>',
    ]
    for worker in workers:
        lines.append(f'<text x="{x(worker):.1f}" y="{height - 38}" text-anchor="middle" font-family="sans-serif" font-size="12">{worker}</text>')
    for tick in range(int(maximum) + 1):
        lines.append(f'<line x1="{left}" y1="{y(tick):.1f}" x2="{left + plot_width}" y2="{y(tick):.1f}" stroke="#ddd"/>')
        lines.append(f'<text x="{left - 10}" y="{y(tick) + 4:.1f}" text-anchor="end" font-family="sans-serif" font-size="12">{tick}</text>')
    ideal = " ".join(f"{x(worker):.1f},{y(worker):.1f}" for worker in workers)
    lines.append(f'<polyline points="{ideal}" fill="none" stroke="#999" stroke-dasharray="6 4"/>')

    grouped = defaultdict(list)
    for row in summaries:
        grouped[row["mode"]].append(row)
    legend_x = left + 12
    for index, (mode, rows) in enumerate(sorted(grouped.items())):
        rows.sort(key=lambda row: row["workers"])
        points = " ".join(f'{x(row["workers"]):.1f},{y(row["speedup"]):.1f}' for row in rows)
        colour = colours.get(mode, "#264653")
        lines.append(f'<polyline points="{points}" fill="none" stroke="{colour}" stroke-width="3"/>')
        for row in rows:
            lines.append(f'<circle cx="{x(row["workers"]):.1f}" cy="{y(row["speedup"]):.1f}" r="4" fill="{colour}"/>')
        legend_y = top + 18 + index * 22
        lines.append(f'<line x1="{legend_x}" y1="{legend_y}" x2="{legend_x + 24}" y2="{legend_y}" stroke="{colour}" stroke-width="3"/>')
        lines.append(f'<text x="{legend_x + 30}" y="{legend_y + 4}" font-family="sans-serif" font-size="12">{mode}</text>')
    lines.extend([
        f'<text x="{left + plot_width / 2}" y="{height - 8}" text-anchor="middle" font-family="sans-serif" font-size="14">Worker threads/processes</text>',
        f'<text x="18" y="{top + plot_height / 2}" text-anchor="middle" transform="rotate(-90 18 {top + plot_height / 2})" font-family="sans-serif" font-size="14">Speedup</text>',
        '</svg>',
    ])
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--renderer", required=True)
    parser.add_argument("--mpi-renderer")
    parser.add_argument("--mpiexec", default="mpiexec")
    parser.add_argument("--cores", default="1,2,4,8")
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--height", type=int, default=1080)
    parser.add_argument("--max-iter", type=int, default=1000)
    parser.add_argument("--chunk", type=int, default=4)
    parser.add_argument("--csv", default="out/benchmark.csv")
    parser.add_argument("--graph", default="out/speedup.svg")
    args = parser.parse_args()
    cores = sorted({int(value) for value in args.cores.split(",")})
    if args.repeats < 1 or min(cores) < 1:
        parser.error("repeats and core counts must be positive")

    common = ["--width", str(args.width), "--height", str(args.height),
              "--max-iter", str(args.max_iter), "--output", "out/benchmark.ppm"]
    baseline_samples = [run([args.renderer, "--mode", "sequential", *common])
                        for _ in range(args.repeats)]
    baseline = statistics.mean(baseline_samples)
    records = []

    for mode in ("openmp-static", "openmp-dynamic"):
        for workers in cores:
            for sample in range(1, args.repeats + 1):
                seconds = run([args.renderer, "--mode", mode, "--threads",
                               str(workers), "--chunk", str(args.chunk), *common])
                records.append((mode, workers, sample, seconds,
                                baseline / seconds, baseline / seconds / workers))
    if args.mpi_renderer:
        for workers in cores:
            for sample in range(1, args.repeats + 1):
                seconds = run([args.mpiexec, "-n", str(workers + 1),
                               args.mpi_renderer, "--chunk", str(args.chunk), *common])
                records.append(("mpi-dynamic", workers, sample, seconds,
                                baseline / seconds, baseline / seconds / workers))

    csv_path = Path(args.csv)
    csv_path.parent.mkdir(parents=True, exist_ok=True)
    with csv_path.open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output)
        writer.writerow(("mode", "workers", "sample", "seconds", "speedup", "efficiency"))
        writer.writerows(records)

    grouped = defaultdict(list)
    for mode, workers, _, _, speedup, _ in records:
        grouped[(mode, workers)].append(speedup)
    summaries = [{"mode": mode, "workers": workers,
                  "speedup": statistics.mean(values)}
                 for (mode, workers), values in grouped.items()]
    graph_path = Path(args.graph)
    graph_path.parent.mkdir(parents=True, exist_ok=True)
    graph_path.write_text(make_svg(summaries), encoding="utf-8")
    print(f"baseline_seconds={baseline:.6f} csv={csv_path} graph={graph_path}")


if __name__ == "__main__":
    main()

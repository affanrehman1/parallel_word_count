#!/usr/bin/env python3
import os
import sys
import csv
import argparse

def plot_benchmarks(csv_path, output_dir="results"):
    import matplotlib
    matplotlib.use("Agg")  # Headless backend for WSL / server execution
    import matplotlib.pyplot as plt

    if not os.path.exists(csv_path):
        print(f"Error: CSV file not found: {csv_path}")
        sys.exit(1)

    os.makedirs(output_dir, exist_ok=True)

    processes = []
    parallel_times = []
    compute_times = []
    comm_times = []
    speedups = []
    efficiencies = []
    seq_time = 0.0
    dataset_mb = 0.0

    with open(csv_path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            p = int(row["processes"])
            processes.append(p)
            parallel_times.append(float(row["parallel_time_sec"]))
            compute_times.append(float(row["compute_time_sec"]))
            comm_times.append(float(row["comm_time_sec"]))
            speedups.append(float(row["speedup"]))
            efficiencies.append(float(row["efficiency_pct"]))
            seq_time = float(row["sequential_time_sec"])
            dataset_mb = float(row["dataset_mb"])

    # Estimate serial fraction for Amdahl's Law curve: f = (1/S - 1/P) / (1 - 1/P)
    f_serial = 0.05
    if len(processes) > 1 and processes[-1] > 1:
        last_s = speedups[-1]
        last_p = processes[-1]
        if last_s > 1.0 and last_p > 1:
            raw_f = (1.0 / last_s - 1.0 / last_p) / (1.0 - 1.0 / last_p)
            f_serial = max(0.01, min(0.99, raw_f))

    # ----------------------------------------------------
    # Plot 1: Speedup vs Process Count
    # ----------------------------------------------------
    plt.figure(figsize=(8, 6), dpi=300)
    plt.plot(processes, speedups, marker="o", color="#1f77b4", linewidth=2.5, markersize=8, label="Measured Speedup")
    plt.plot(processes, processes, linestyle="--", color="#2ca02c", linewidth=2, label="Ideal Linear Speedup ($S = P$)")

    # Amdahl's Law theoretical line
    p_smooth = [1 + i * 0.1 for i in range(int((processes[-1] - 1) * 10) + 1)]
    amdahl_speedup = [1.0 / (f_serial + (1.0 - f_serial) / p_val) for p_val in p_smooth]
    plt.plot(p_smooth, amdahl_speedup, linestyle=":", color="#d62728", linewidth=2, label=f"Amdahl's Law ($f={f_serial:.2f}$)")

    plt.title(f"MPI Parallel Speedup on Large Corpus ({dataset_mb:.1f} MB)", fontsize=14, fontweight="bold", pad=12)
    plt.xlabel("Number of MPI Processes ($P$)", fontsize=12)
    plt.ylabel("Speedup ($S = T_{seq} / T_{par}$)", fontsize=12)
    plt.xticks(processes)
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend(fontsize=11)
    plt.tight_layout()

    speedup_path = os.path.join(output_dir, "speedup_curve.png")
    plt.savefig(speedup_path)
    plt.close()
    print(f"  [SAVED] {speedup_path}")

    # ----------------------------------------------------
    # Plot 2: Parallel Efficiency vs Process Count
    # ----------------------------------------------------
    plt.figure(figsize=(8, 6), dpi=300)
    plt.plot(processes, efficiencies, marker="s", color="#ff7f0e", linewidth=2.5, markersize=8, label="Measured Efficiency")
    plt.axhline(100.0, linestyle="--", color="#2ca02c", linewidth=2, label="Ideal Efficiency (100%)")

    plt.title(f"Parallel Efficiency Scaling ({dataset_mb:.1f} MB)", fontsize=14, fontweight="bold", pad=12)
    plt.xlabel("Number of MPI Processes ($P$)", fontsize=12)
    plt.ylabel("Efficiency ($E = S / P \\times 100\\%$)", fontsize=12)
    plt.xticks(processes)
    plt.ylim(0, 115)
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend(fontsize=11)
    plt.tight_layout()

    efficiency_path = os.path.join(output_dir, "efficiency_curve.png")
    plt.savefig(efficiency_path)
    plt.close()
    print(f"  [SAVED] {efficiency_path}")

    # ----------------------------------------------------
    # Plot 3: Execution Time Breakdown (Compute vs Comm)
    # ----------------------------------------------------
    plt.figure(figsize=(8, 6), dpi=300)
    bar_width = 0.4
    x_indices = list(range(len(processes)))

    p1 = plt.bar(x_indices, compute_times, width=bar_width, label="Computation (Tokenize & Hash)", color="#3470a3")
    p2 = plt.bar(x_indices, comm_times, width=bar_width, bottom=compute_times, label="Communication (MPI Gather & Merge)", color="#e27c7c")

    plt.axhline(seq_time, linestyle="--", color="#333333", linewidth=1.8, label=f"Sequential Baseline ($T_{{seq}}={seq_time:.3f}s$)")

    plt.title(f"Runtime Breakdown: Compute vs. Communication ({dataset_mb:.1f} MB)", fontsize=14, fontweight="bold", pad=12)
    plt.xlabel("Number of MPI Processes ($P$)", fontsize=12)
    plt.ylabel("Execution Time (seconds)", fontsize=12)
    plt.xticks(x_indices, [f"{p} Procs" for p in processes])
    plt.grid(True, axis="y", linestyle="--", alpha=0.6)
    plt.legend(fontsize=11)
    plt.tight_layout()

    breakdown_path = os.path.join(output_dir, "runtime_breakdown.png")
    plt.savefig(breakdown_path)
    plt.close()
    print(f"  [SAVED] {breakdown_path}")

    print(f"\nAll 3 performance graphs successfully generated in '{output_dir}/'!")

def main():
    parser = argparse.ArgumentParser(description="Generate high-resolution performance plots for Parallel Word Count.")
    parser.add_argument("--input", type=str, default="results/benchmark_metrics.csv", help="Input benchmark CSV path")
    parser.add_argument("--output_dir", type=str, default="results", help="Directory where graph PNGs will be saved")
    args = parser.parse_args()

    plot_benchmarks(args.input, args.output_dir)

if __name__ == "__main__":
    main()

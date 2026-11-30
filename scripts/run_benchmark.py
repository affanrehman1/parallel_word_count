#!/usr/bin/env python3
import os
import sys
import re
import csv
import subprocess
import argparse

def run_command(cmd):
    proc = subprocess.run(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if proc.returncode != 0:
        print(f"Error executing command: {cmd}")
        print(f"STDERR:\n{proc.stderr}")
        sys.exit(1)
    return proc.stdout

def parse_time(output, pattern):
    match = re.search(pattern, output)
    if match:
        return float(match.group(1))
    return 0.0

def run_benchmark(input_file, procs_list, output_csv, runs_per_config=3):
    os.makedirs(os.path.dirname(os.path.abspath(output_csv)), exist_ok=True)
    file_bytes = os.path.getsize(input_file)

    print("==========================================================================")
    print("Parallel Word Count - Performance Benchmarking Suite")
    print("==========================================================================")
    print(f"Target Dataset : {input_file} ({file_bytes / (1024 * 1024):.2f} MB)")
    print(f"Processes      : {procs_list}")
    print(f"Runs per config: {runs_per_config} (reporting median)\n")

    # 1. Benchmark Sequential Baseline (T_seq)
    print("[1/2] Benchmarking Sequential Baseline...")
    seq_times = []
    for r in range(runs_per_config):
        out = run_command(f"./word_count_seq {input_file} results/bench_seq.csv 10")
        t = parse_time(out, r"Execution time \(T_seq\):\s*([\d\.]+)\s*seconds")
        seq_times.append(t)
        print(f"  Run {r + 1}/{runs_per_config}: {t:.4f}s")

    seq_times.sort()
    t_seq = seq_times[len(seq_times) // 2]
    print(f"  -> Median Sequential Time (T_1): {t_seq:.4f}s\n")

    # 2. Benchmark MPI Parallel across process counts (T_par)
    print("[2/2] Benchmarking MPI Parallel Implementations...")
    results = []

    for p in procs_list:
        print(f"  -> Process count: {p}")
        p_times = []
        p_compute_times = []
        p_comm_times = []

        for r in range(runs_per_config):
            out = run_command(f"mpirun --oversubscribe -np {p} ./word_count_mpi {input_file} results/bench_mpi_{p}p.csv 10")
            t_par = parse_time(out, r"Total elapsed time \(T_par\)\s*:\s*([\d\.]+)\s*seconds")
            t_comp = parse_time(out, r"Max local computation time\s*:\s*([\d\.]+)\s*seconds")
            t_comm = parse_time(out, r"Max communication/reduction\s*:\s*([\d\.]+)\s*seconds")

            p_times.append(t_par)
            p_compute_times.append(t_comp)
            p_comm_times.append(t_comm)

        p_times.sort()
        p_compute_times.sort()
        p_comm_times.sort()

        median_t_par = p_times[len(p_times) // 2]
        median_comp = p_compute_times[len(p_compute_times) // 2]
        median_comm = p_comm_times[len(p_comm_times) // 2]

        speedup = t_seq / median_t_par if median_t_par > 0 else 0.0
        efficiency = (speedup / p) * 100.0 if p > 0 else 0.0

        print(f"     Time: {median_t_par:.4f}s | Speedup: {speedup:.2f}x | Efficiency: {efficiency:.1f}% (Compute: {median_comp:.4f}s, Comm: {median_comm:.4f}s)")

        results.append({
            "processes": p,
            "sequential_time_sec": round(t_seq, 4),
            "parallel_time_sec": round(median_t_par, 4),
            "compute_time_sec": round(median_comp, 4),
            "comm_time_sec": round(median_comm, 4),
            "speedup": round(speedup, 4),
            "efficiency_pct": round(efficiency, 2),
            "dataset_mb": round(file_bytes / (1024 * 1024), 2)
        })

    # Save benchmark records to CSV
    with open(output_csv, "w", newline="", encoding="utf-8") as f:
        fieldnames = ["processes", "sequential_time_sec", "parallel_time_sec", "compute_time_sec", "comm_time_sec", "speedup", "efficiency_pct", "dataset_mb"]
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for row in results:
            writer.writerow(row)

    print("\n==========================================================================")
    print(f"Benchmark completed successfully! Results written to: {output_csv}")
    print("==========================================================================")

def main():
    parser = argparse.ArgumentParser(description="Automated MPI Parallel Word Count Benchmarking Harness.")
    parser.add_argument("--input", type=str, default="data/sample.txt", help="Input dataset path")
    parser.add_argument("--procs", type=str, default="1,2,4", help="Comma-separated process counts (e.g. 1,2,4,8)")
    parser.add_argument("--runs", type=int, default=3, help="Number of benchmark runs per process configuration")
    parser.add_argument("--output", type=str, default="results/benchmark_metrics.csv", help="Output metrics CSV")
    args = parser.parse_args()

    procs_list = [int(p.strip()) for p in args.procs.split(",") if p.strip()]
    run_benchmark(args.input, procs_list, args.output, args.runs)

if __name__ == "__main__":
    main()

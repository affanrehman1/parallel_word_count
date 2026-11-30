#!/usr/bin/env python3
import os
import sys
import subprocess
import csv

def run_command(cmd):
    proc = subprocess.run(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if proc.returncode != 0:
        print(f"Error running command: {cmd}")
        print(f"STDERR:\n{proc.stderr}")
        sys.exit(1)
    return proc.stdout

def load_csv_counts(filepath):
    counts = {}
    with open(filepath, "r", encoding="utf-8") as f:
        reader = csv.reader(f)
        for row in reader:
            if not row or row[0].startswith("#") or row[0] == "rank":
                continue
            word = row[1]
            count = int(row[2])
            counts[word] = count
    return counts

def verify_correctness(input_file, procs_list=[1, 2, 4]):
    os.makedirs("results", exist_ok=True)
    seq_csv = "results/verify_seq.csv"

    print("==================================================")
    print("Parallel Word Count - Correctness Verification")
    print("==================================================")
    print(f"Input file: {input_file} ({os.path.getsize(input_file)} bytes)\n")

    print("[1/2] Running sequential baseline...")
    run_command(f"./word_count_seq {input_file} {seq_csv} 10")
    seq_counts = load_csv_counts(seq_csv)
    total_seq_words = sum(seq_counts.values())
    unique_seq_words = len(seq_counts)
    print(f"  -> Sequential: {total_seq_words} total words, {unique_seq_words} unique words")

    print("\n[2/2] Running MPI parallel verification across process counts...")
    for p in procs_list:
        mpi_csv = f"results/verify_mpi_{p}p.csv"
        print(f"  -> Testing MPI with {p} process(es)...")
        run_command(f"mpirun --oversubscribe -np {p} ./word_count_mpi {input_file} {mpi_csv} 10")

        mpi_counts = load_csv_counts(mpi_csv)
        total_mpi_words = sum(mpi_counts.values())
        unique_mpi_words = len(mpi_counts)

        if total_seq_words != total_mpi_words:
            print(f"     [FAIL] Word count mismatch at {p} processes: seq={total_seq_words}, mpi={total_mpi_words}")
            sys.exit(1)

        if unique_seq_words != unique_mpi_words:
            print(f"     [FAIL] Vocabulary size mismatch at {p} processes: seq={unique_seq_words}, mpi={unique_mpi_words}")
            sys.exit(1)

        for word, count in seq_counts.items():
            if word not in mpi_counts:
                print(f"     [FAIL] Missing word '{word}' in MPI output ({p} procs)")
                sys.exit(1)
            if mpi_counts[word] != count:
                print(f"     [FAIL] Count mismatch for '{word}' at {p} procs: seq={count}, mpi={mpi_counts[word]}")
                sys.exit(1)

        print(f"     [PASS] Exact match verified ({total_mpi_words} words, {unique_mpi_words} unique)")

    print("\n==================================================")
    print("SUCCESS: MPI parallel results are 100% identical")
    print("to the sequential baseline across all process counts!")
    print("==================================================")

if __name__ == "__main__":
    target_file = sys.argv[1] if len(sys.argv) > 1 else "data/sample.txt"
    verify_correctness(target_file)

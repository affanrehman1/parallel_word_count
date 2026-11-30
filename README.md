# Parallel Word Count / Text Processing on Large Corpora

A high-performance parallel word frequency counter designed for multi-gigabyte text corpora using MPI (Message Passing Interface) and C.

---

## 📌 Project Overview
This project processes massive text corpora (such as multi-gigabyte Wikipedia dumps or web crawls) to count the occurrences of every distinct word. It implements:
1. **Sequential Baseline (`word_count_seq`):** A highly optimized, cache-friendly single-threaded implementation using 64 MB buffered streaming and an open-addressing hash table.
2. **Distributed Parallel Implementation (`word_count_mpi`):** An MPI distributed memory implementation that partitions file byte ranges, resolves word boundaries across processes with zero communication, counts words locally in parallel, and merges dictionaries using a binary serialization reduction protocol.
3. **Automated Verification & Benchmarking Suite:** Scripts to verify exact mathematical correctness, run multi-process scaling experiments, and generate publication-quality speedup and efficiency curves.

---

## 🏛️ System Architecture

```
                          Large Text Corpus (Disk)
                                     │
           ┌─────────────────────────┼─────────────────────────┐
           ▼                         ▼                         ▼
   [Process 0: Rank 0]       [Process 1: Rank 1]       [Process P-1: Rank P-1]
           │                         │                         │
  adjust_chunk_boundaries   adjust_chunk_boundaries   adjust_chunk_boundaries
           │                         │                         │
    Buffered Streaming        Buffered Streaming        Buffered Streaming
           │                         │                         │
     Fast Tokenizer            Fast Tokenizer            Fast Tokenizer
           │                         │                         │
    Local Hash Map            Local Hash Map            Local Hash Map
           │                         │                         │
           │                  hashmap_serialize         hashmap_serialize
           │                         │                         │
           │                     MPI_Send                  MPI_Send
           │                         │                         │
           ▼                         ▼                         ▼
     Local Merge ◄────────────── MPI_Recv ◄──────────────── MPI_Recv
           │
     Global Hash Map (Rank 0)
           │
   Quicksort ($O(n \log n)$)
           │
   ┌───────┴───────┐
   ▼               ▼
Top-K Console   CSV Export
```

### Key Technical Innovations
- **Cache-Friendly Open-Addressing Hash Table:** Uses 64-bit FNV-1a hashing with linear probing, maintaining an $O(1)$ amortized lookup cost and load factor $\le 0.7$.
- **Zero-Communication Boundary Resolution:** Eliminates the word-splitting boundary problem. If a chunk partition cuts a word in half, the preceding process extends its boundary forward to swallow the remaining word, while the succeeding process skips it.
- **Binary Wire Protocol Serialization:** Flattens dynamic hash tables into contiguous memory buffers (`[uint16_t len][char word[]][uint64_t count]`), enabling high-speed dictionary transmission over MPI.

---

## 📂 Project Directory Structure

```
parallel_word_count/
├── Makefile                      # Build automation system
├── README.md                     # Comprehensive project documentation
├── src/
│   ├── common/                   # Shared core modules
│   │   ├── tokenizer.h / .c      # Alphanumeric word extraction & lowercase normalization
│   │   ├── hashmap.h / .c        # Open-addressing hash table with dynamic resizing
│   │   ├── file_reader.h / .c    # 64 MB buffered streaming file reader
│   │   └── serialize.h / .c      # Binary dictionary serialization protocol
│   ├── sequential/               # Sequential baseline implementation
│   │   └── main.c                # Standalone sequential driver with timing
│   └── mpi_parallel/             # Distributed parallel implementation
│       ├── mpi_utils.h / .c      # File range partitioning, boundary fix & dictionary reduction
│       └── main.c                # MPI parallel driver with profiling metrics
├── scripts/                      # Automation & evaluation suite
│   ├── generate_corpus.py        # Scalable Zipfian-distribution corpus generator
│   ├── verify_correctness.py     # Automated multi-process correctness verification harness
│   ├── run_benchmark.py          # Multi-iteration benchmark logger (Speedup & Efficiency)
│   └── plot_metrics.py           # 300-DPI performance graph generator
├── tests/                        # Automated unit tests
│   ├── test_common.c             # Tokenizer and hash map unit tests
│   ├── test_boundary.c           # Word boundary cut unit tests
│   ├── test_serialize.c          # Serialization roundtrip unit tests
│   └── test_mpi_utils.c          # File range partitioning unit tests
├── data/                         # Text corpora datasets (gitignored)
└── results/                      # Output CSVs and performance plots (gitignored)
```

---

## ⚙️ Compilation & Build Instructions

### Prerequisites
- **Compiler:** `gcc` (with C99 support)
- **MPI Library:** OpenMPI or MPICH (`mpicc`, `mpirun`)
- **Python:** Python 3.8+ with `matplotlib`
- **Make:** GNU Make

### Build Targets
```bash
# Build both sequential and MPI parallel executables:
make all

# Build only sequential:
make seq

# Build only MPI:
make mpi

# Run all unit tests:
make test

# Clean build artifacts:
make clean
```

---

## 🚀 Running the Executables

### 1. Sequential Execution
```bash
./word_count_seq <input_file> [output_csv] [top_k]

# Example:
./word_count_seq data/sample.txt results/seq_output.csv 10
```

### 2. MPI Parallel Execution
```bash
mpirun -np <num_processes> ./word_count_mpi <input_file> [output_csv] [top_k]

# Example (4 processes):
mpirun --oversubscribe -np 4 ./word_count_mpi data/sample.txt results/mpi_output.csv 10
```

---

## 🧪 Verification & Benchmarking Workflow

### Step 1: Generate Scalable Test Corpora
```bash
# Generate 100 MB test corpus with Zipfian natural word distribution:
python3 scripts/generate_corpus.py --size 100MB --output data/corpus_100mb.txt
```

### Step 2: Automated Correctness Verification
Verifies total words, vocabulary size, and word-by-word counts across process counts ($P = 1, 2, 4$):
```bash
python3 scripts/verify_correctness.py data/corpus_100mb.txt
```

### Step 3: Run Scaling Benchmarks
Executes multi-run trials (reporting median times) and logs Speedup and Efficiency to CSV:
```bash
python3 scripts/run_benchmark.py --input data/corpus_100mb.txt --procs 1,2,4,8 --runs 3 --output results/benchmark_metrics.csv
```

### Step 4: Generate Performance Graphs
Generates 300-DPI publication charts for your report:
```bash
python3 scripts/plot_metrics.py --input results/benchmark_metrics.csv --output_dir results
```
Output charts:
- `results/speedup_curve.png`: Measured vs. Ideal Linear vs. Amdahl's Law Speedup.
- `results/efficiency_curve.png`: Parallel Efficiency percentage across process counts.
- `results/runtime_breakdown.png`: Stacked bar chart of Computation vs. Communication overhead.

---

## 📊 Performance Formulas

| Metric | Mathematical Formula | Description |
|---|---|---|
| **Speedup ($S$)** | $S = \frac{T_1}{T_P}$ | Ratio of sequential runtime to parallel runtime on $P$ processes. |
| **Efficiency ($E$)** | $E = \frac{S}{P} \times 100\%$ | Fraction of processing capability effectively utilized ($100\%$ is ideal). |
| **Amdahl's Law** | $S_{\text{max}} = \frac{1}{f + \frac{1 - f}{P}}$ | Theoretical upper bound on speedup, where $f$ is the non-parallelizable serial fraction. |
| **Throughput** | $\frac{\text{Total Words Processed}}{\text{Elapsed Time (seconds)}}$ | Processing rate normalized in words per second. |

---

## 📄 License
Developed for academic purposes under the Parallel & Distributed Computing (PDC) course curriculum.

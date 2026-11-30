# Parallel Word Count / Text Processing on Large Corpora

A high-performance parallel word frequency counter for multi-gigabyte text corpora using MPI.

## Overview

**Course:** Parallel & Distributed Computing (PDC)  
**Objective:** Count every distinct word across a large text corpus using MPI, measure parallel speedup, and analyze scaling efficiency.

### Features
- Sequential baseline with buffered I/O for arbitrarily large files
- MPI parallel implementation with file chunking and boundary-word resolution
- Automated benchmarking across varying process counts
- Performance visualization (speedup, efficiency, scaling plots)

## Project Structure

```
parallel_word_count/
├── Makefile                  # Build system
├── README.md
├── src/
│   ├── common/               # Shared modules (tokenizer, hash map, utilities)
│   ├── sequential/           # Sequential baseline
│   └── mpi_parallel/         # MPI distributed parallel version
├── scripts/                  # Corpus generation, benchmarking, plotting
├── tests/                    # Unit and correctness tests
├── data/                     # Input corpus files (not tracked)
└── results/                  # Benchmark outputs and graphs (not tracked)
```

## Build

Requires: GCC, MPI (MPICH/OpenMPI), Python 3, Make

```bash
make all       # Build both versions
make seq       # Sequential only
make mpi       # MPI only
make test      # Run unit test suite
```

## Usage

```bash
./word_count_seq data/corpus.txt                    # Sequential
mpirun -np 4 ./word_count_mpi data/corpus.txt       # Parallel (4 processes)
```

## Performance Metrics

| Metric         | Formula                |
|----------------|------------------------|
| Speedup        | S = T_seq / T_parallel |
| Efficiency     | E = S / P              |
| Amdahl's Law   | S = 1 / (f + (1-f)/P) |

## License

Developed for academic purposes.

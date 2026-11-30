#ifndef MPI_UTILS_H
#define MPI_UTILS_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t start_byte;
    size_t end_byte;
    size_t chunk_bytes;
} file_range_t;

/* Partition total_file_size across num_procs for rank */
file_range_t calculate_file_range(size_t total_file_size, int rank, int num_procs);

/* Query total byte size of a file; returns 0 on failure */
size_t get_file_size(const char *filepath);

/* Adjusts [start, end) byte boundaries so words cut across chunks are not split or duplicated.
 * Returns adjusted chunk size, or 0 if rank has nothing left to process. */
size_t adjust_chunk_boundaries(FILE *fp, size_t total_file_size, int rank, int num_procs,
                              size_t *adjusted_start, size_t *adjusted_end);

#endif /* MPI_UTILS_H */

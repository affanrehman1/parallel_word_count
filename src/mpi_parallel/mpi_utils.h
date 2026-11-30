#ifndef MPI_UTILS_H
#define MPI_UTILS_H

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

#endif /* MPI_UTILS_H */

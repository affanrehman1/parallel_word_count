#ifndef MPI_UTILS_H
#define MPI_UTILS_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include "../common/hashmap.h"

#define MPI_READ_BUFFER_SIZE (64 * 1024 * 1024)

typedef struct {
    size_t start_byte;
    size_t end_byte;
    size_t chunk_bytes;
} file_range_t;

/* Partition total_file_size across num_procs for rank */
file_range_t calculate_file_range(size_t total_file_size, int rank, int num_procs);

/* Query total byte size of a file; returns 0 on failure */
size_t get_file_size(const char *filepath);

/* Adjusts [start, end) byte boundaries so words cut across chunks are not split or duplicated */
size_t adjust_chunk_boundaries(FILE *fp, size_t total_file_size, int rank, int num_procs,
                              size_t *adjusted_start, size_t *adjusted_end);

/* Reads adjusted byte range in bounded buffer chunks and counts word frequencies into map */
uint64_t process_local_chunk(FILE *fp, size_t start_offset, size_t end_offset, hashmap_t *map);

#endif /* MPI_UTILS_H */

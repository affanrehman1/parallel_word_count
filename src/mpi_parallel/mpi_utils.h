#ifndef MPI_UTILS_H
#define MPI_UTILS_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <mpi.h>
#include "../common/hashmap.h"

#define MPI_READ_BUFFER_SIZE (64 * 1024 * 1024)

typedef struct {
    size_t start_byte;
    size_t end_byte;
    size_t chunk_bytes;
} file_range_t;

file_range_t calculate_file_range(size_t total_file_size, int rank, int num_procs);
size_t get_file_size(const char *filepath);

size_t adjust_chunk_boundaries(FILE *fp, size_t total_file_size, int rank, int num_procs,
                              size_t *adjusted_start, size_t *adjusted_end);

uint64_t process_local_chunk(FILE *fp, size_t start_offset, size_t end_offset, hashmap_t *map);

/* Gathers and merges serialized local dictionaries from all ranks into global_map at root_rank */
int mpi_reduce_dictionaries(hashmap_t *local_map, hashmap_t *global_map, int rank, int num_procs, int root_rank);

#endif /* MPI_UTILS_H */

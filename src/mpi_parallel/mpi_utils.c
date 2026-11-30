#include "mpi_utils.h"
#include <stdio.h>
#include <sys/stat.h>

size_t get_file_size(const char *filepath) {
    if (!filepath) return 0;

    struct stat st;
    if (stat(filepath, &st) != 0) {
        return 0;
    }
    return (size_t)st.st_size;
}

file_range_t calculate_file_range(size_t total_file_size, int rank, int num_procs) {
    file_range_t range;
    range.start_byte = 0;
    range.end_byte = 0;
    range.chunk_bytes = 0;

    if (num_procs <= 0 || rank < 0 || rank >= num_procs || total_file_size == 0) {
        return range;
    }

    size_t base_chunk = total_file_size / (size_t)num_procs;
    size_t remainder = total_file_size % (size_t)num_procs;

    /* Distribute remainder bytes across lower-ranked processes */
    if ((size_t)rank < remainder) {
        range.chunk_bytes = base_chunk + 1;
        range.start_byte = (size_t)rank * (base_chunk + 1);
    } else {
        range.chunk_bytes = base_chunk;
        range.start_byte = remainder * (base_chunk + 1) + ((size_t)rank - remainder) * base_chunk;
    }

    range.end_byte = range.start_byte + range.chunk_bytes;
    return range;
}

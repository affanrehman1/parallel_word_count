#include "mpi_utils.h"
#include "../common/tokenizer.h"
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

size_t adjust_chunk_boundaries(FILE *fp, size_t total_file_size, int rank, int num_procs,
                              size_t *adjusted_start, size_t *adjusted_end) {
    file_range_t range = calculate_file_range(total_file_size, rank, num_procs);
    size_t start = range.start_byte;
    size_t end = range.end_byte;

    /* Rank 0 starts at byte 0; higher ranks skip partial word from preceding chunk */
    if (rank > 0 && start < total_file_size) {
        fseek(fp, (long)(start - 1), SEEK_SET);
        int prev_char = fgetc(fp);
        int curr_char = fgetc(fp);

        if (is_word_char((char)prev_char) && is_word_char((char)curr_char)) {
            /* Sits mid-word; advance until first delimiter */
            while (curr_char != EOF && is_word_char((char)curr_char) && start < total_file_size) {
                start++;
                curr_char = fgetc(fp);
            }
        }
    }

    /* Extend end boundary to capture full final word */
    if (rank < num_procs - 1 && end < total_file_size) {
        fseek(fp, (long)end, SEEK_SET);
        int c = fgetc(fp);
        while (c != EOF && is_word_char((char)c)) {
            end++;
            c = fgetc(fp);
        }
    }

    if (start >= end) {
        *adjusted_start = start;
        *adjusted_end = start;
        return 0;
    }

    *adjusted_start = start;
    *adjusted_end = end;
    return end - start;
}

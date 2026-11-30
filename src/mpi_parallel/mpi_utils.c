#include "mpi_utils.h"
#include "../common/tokenizer.h"
#include "../common/serialize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

    if (rank > 0 && start < total_file_size) {
        fseek(fp, (long)(start - 1), SEEK_SET);
        int prev_c = fgetc(fp);
        int curr_c = fgetc(fp);

        if (is_word_char((char)prev_c) && is_word_char((char)curr_c)) {
            while (curr_c != EOF && is_word_char((char)curr_c) && start < total_file_size) {
                start++;
                curr_c = fgetc(fp);
            }
        }
    }

    if (rank < num_procs - 1 && end < total_file_size) {
        fseek(fp, (long)(end - 1), SEEK_SET);
        int prev_c = fgetc(fp);
        int curr_c = fgetc(fp);

        if (is_word_char((char)prev_c) && is_word_char((char)curr_c)) {
            while (curr_c != EOF && is_word_char((char)curr_c) && end < total_file_size) {
                end++;
                curr_c = fgetc(fp);
            }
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

uint64_t process_local_chunk(FILE *fp, size_t start_offset, size_t end_offset, hashmap_t *map) {
    if (!fp || !map || start_offset >= end_offset) {
        return 0;
    }

    size_t total_bytes_to_read = end_offset - start_offset;
    size_t bytes_remaining = total_bytes_to_read;
    uint64_t local_words = 0;

    fseek(fp, (long)start_offset, SEEK_SET);

    size_t buf_capacity = (MPI_READ_BUFFER_SIZE < bytes_remaining) ? MPI_READ_BUFFER_SIZE : bytes_remaining;
    char *buffer = (char *)malloc(buf_capacity + 1);
    if (!buffer) return 0;

    char word[MAX_WORD_LEN];
    size_t leftover_len = 0;

    while (bytes_remaining > 0 || leftover_len > 0) {
        size_t space = buf_capacity - leftover_len;
        size_t to_read = (bytes_remaining < space) ? bytes_remaining : space;
        size_t bytes_read = 0;

        if (to_read > 0) {
            bytes_read = fread(buffer + leftover_len, 1, to_read, fp);
            bytes_remaining -= bytes_read;
        }

        size_t total = leftover_len + bytes_read;
        if (total == 0) break;

        size_t valid_end = total;
        if (bytes_remaining > 0) {
            while (valid_end > 0 && is_word_char(buffer[valid_end - 1])) {
                valid_end--;
            }
            if (valid_end == 0) {
                valid_end = total;
            }
        }

        tokenizer_t tok;
        tokenizer_init(&tok, buffer, valid_end);

        while (tokenizer_next(&tok, word)) {
            hashmap_increment(map, word);
            local_words++;
        }

        if (bytes_remaining > 0) {
            size_t leftover = total - valid_end;
            if (leftover > 0) {
                memmove(buffer, buffer + valid_end, leftover);
            }
            leftover_len = leftover;
        } else {
            leftover_len = 0;
        }

        if (bytes_read == 0 && bytes_remaining > 0) {
            break;
        }
    }

    free(buffer);
    return local_words;
}

int mpi_reduce_dictionaries(hashmap_t *local_map, hashmap_t *global_map, int rank, int num_procs, int root_rank) {
    size_t local_bytes = 0;
    size_t local_count = 0;
    char *local_buf = hashmap_serialize(local_map, &local_bytes, &local_count);

    /* Gather serialized byte lengths at root */
    unsigned long long send_len = (unsigned long long)local_bytes;
    unsigned long long *recv_lens = NULL;

    if (rank == root_rank) {
        recv_lens = (unsigned long long *)malloc((size_t)num_procs * sizeof(unsigned long long));
    }

    MPI_Gather(&send_len, 1, MPI_UNSIGNED_LONG_LONG,
               recv_lens, 1, MPI_UNSIGNED_LONG_LONG,
               root_rank, MPI_COMM_WORLD);

    if (rank == root_rank) {
        /* Merge root's own local entries first */
        if (local_buf && local_bytes > 0) {
            hashmap_deserialize_and_merge(global_map, local_buf, local_bytes);
        }

        /* Receive and merge dictionaries from each worker rank */
        for (int p = 0; p < num_procs; p++) {
            if (p == root_rank) continue;

            size_t p_bytes = (size_t)recv_lens[p];
            if (p_bytes > 0) {
                char *recv_buf = (char *)malloc(p_bytes);
                if (recv_buf) {
                    MPI_Recv(recv_buf, (int)p_bytes, MPI_BYTE, p, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    hashmap_deserialize_and_merge(global_map, recv_buf, p_bytes);
                    free(recv_buf);
                }
            }
        }
        free(recv_lens);
    } else {
        /* Worker rank sends serialized buffer to root */
        if (local_bytes > 0 && local_buf) {
            MPI_Send(local_buf, (int)local_bytes, MPI_BYTE, root_rank, 0, MPI_COMM_WORLD);
        }
    }

    if (local_buf) {
        free(local_buf);
    }

    return 1;
}

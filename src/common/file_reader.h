#ifndef FILE_READER_H
#define FILE_READER_H

#include <stdio.h>
#include <stddef.h>

#define CHUNK_BUFFER_SIZE (64 * 1024 * 1024)

typedef struct {
    FILE *fp;
    char *buffer;
    size_t buffer_size;
    size_t leftover_len;
} file_reader_t;

file_reader_t *file_reader_open(const char *filepath, size_t buffer_size);
void file_reader_close(file_reader_t *reader);

/* Reads next chunk; returns valid bytes in *out_bytes, 0 at EOF */
int file_reader_read_chunk(file_reader_t *reader, char **out_buffer, size_t *out_bytes);

#endif /* FILE_READER_H */

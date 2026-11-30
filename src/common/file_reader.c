#include "file_reader.h"
#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>

file_reader_t *file_reader_open(const char *filepath, size_t buffer_size) {
    if (!filepath || buffer_size == 0) return NULL;

    FILE *fp = fopen(filepath, "rb");
    if (!fp) return NULL;

    file_reader_t *reader = (file_reader_t *)malloc(sizeof(file_reader_t));
    if (!reader) {
        fclose(fp);
        return NULL;
    }

    reader->fp = fp;
    reader->buffer_size = buffer_size;
    reader->leftover_len = 0;

    /* Allocate buffer with extra space for null terminator */
    reader->buffer = (char *)malloc(buffer_size + 1);
    if (!reader->buffer) {
        fclose(fp);
        free(reader);
        return NULL;
    }

    return reader;
}

void file_reader_close(file_reader_t *reader) {
    if (!reader) return;
    if (reader->fp) {
        fclose(reader->fp);
    }
    if (reader->buffer) {
        free(reader->buffer);
    }
    free(reader);
}

int file_reader_read_chunk(file_reader_t *reader, char **out_buffer, size_t *out_bytes) {
    if (!reader || !reader->fp) return 0;

    /* Read new data directly after any leftover bytes from previous chunk */
    size_t space_available = reader->buffer_size - reader->leftover_len;
    size_t bytes_read = fread(reader->buffer + reader->leftover_len, 1, space_available, reader->fp);
    size_t total_bytes = reader->leftover_len + bytes_read;

    if (total_bytes == 0) {
        return 0;
    }

    /* At end of file, return entire remaining buffer */
    if (bytes_read < space_available && feof(reader->fp)) {
        reader->buffer[total_bytes] = '\0';
        *out_buffer = reader->buffer;
        *out_bytes = total_bytes;
        reader->leftover_len = 0;
        return 1;
    }

    /* Backtrack from end of chunk to find last non-word boundary */
    size_t valid_end = total_bytes;
    while (valid_end > 0 && is_word_char(reader->buffer[valid_end - 1])) {
        valid_end--;
    }

    /* In the edge case where the entire buffer is one continuous word */
    if (valid_end == 0) {
        valid_end = total_bytes;
    }

    size_t leftover_count = total_bytes - valid_end;

    /* Allocate caller buffer slice */
    char *chunk_slice = (char *)malloc(valid_end + 1);
    if (!chunk_slice) return 0;

    memcpy(chunk_slice, reader->buffer, valid_end);
    chunk_slice[valid_end] = '\0';

    *out_buffer = chunk_slice;
    *out_bytes = valid_end;

    /* Shift leftover word prefix to the start of reader buffer for next read */
    if (leftover_count > 0) {
        memmove(reader->buffer, reader->buffer + valid_end, leftover_count);
    }
    reader->leftover_len = leftover_count;

    return 1;
}

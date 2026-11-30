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

    size_t space = reader->buffer_size - reader->leftover_len;
    size_t bytes_read = fread(reader->buffer + reader->leftover_len, 1, space, reader->fp);
    size_t total = reader->leftover_len + bytes_read;

    if (total == 0) {
        return 0;
    }

    /* Check if this is the final read */
    if (bytes_read < space && feof(reader->fp)) {
        char *slice = (char *)malloc(total + 1);
        if (!slice) return 0;
        memcpy(slice, reader->buffer, total);
        slice[total] = '\0';
        *out_buffer = slice;
        *out_bytes = total;
        reader->leftover_len = 0;
        return 1;
    }

    /* Backtrack to last word boundary */
    size_t valid_end = total;
    while (valid_end > 0 && is_word_char(reader->buffer[valid_end - 1])) {
        valid_end--;
    }

    if (valid_end == 0) {
        valid_end = total;
    }

    size_t leftover = total - valid_end;

    char *slice = (char *)malloc(valid_end + 1);
    if (!slice) return 0;
    memcpy(slice, reader->buffer, valid_end);
    slice[valid_end] = '\0';

    *out_buffer = slice;
    *out_bytes = valid_end;

    if (leftover > 0) {
        memmove(reader->buffer, reader->buffer + valid_end, leftover);
    }
    reader->leftover_len = leftover;

    return 1;
}

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../common/tokenizer.h"
#include "../common/hashmap.h"
#include "../common/file_reader.h"

static double get_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    const char *filepath = argv[1];
    file_reader_t *reader = file_reader_open(filepath, CHUNK_BUFFER_SIZE);
    if (!reader) {
        fprintf(stderr, "Error: failed to open file '%s'\n", filepath);
        return 1;
    }

    hashmap_t *map = hashmap_create(65536);
    if (!map) {
        fprintf(stderr, "Error: failed to allocate hash map\n");
        file_reader_close(reader);
        return 1;
    }

    uint64_t total_words = 0;
    char *chunk = NULL;
    size_t chunk_bytes = 0;
    char word[MAX_WORD_LEN];

    printf("Processing: %s (sequential)\n", filepath);
    double start_time = get_time_sec();

    while (file_reader_read_chunk(reader, &chunk, &chunk_bytes)) {
        tokenizer_t tok;
        tokenizer_init(&tok, chunk, chunk_bytes);

        while (tokenizer_next(&tok, word)) {
            hashmap_increment(map, word);
            total_words++;
        }

        free(chunk);
    }

    double end_time = get_time_sec();
    double elapsed = end_time - start_time;

    printf("\nExecution Summary (Sequential Baseline):\n");
    printf("  Total words processed : %llu\n", (unsigned long long)total_words);
    printf("  Unique words found    : %zu\n", map->size);
    printf("  Execution time (T_seq): %.4f seconds\n", elapsed);
    if (elapsed > 0.0) {
        printf("  Throughput            : %.2f words/sec\n", (double)total_words / elapsed);
    }

    hashmap_destroy(map);
    file_reader_close(reader);

    return 0;
}

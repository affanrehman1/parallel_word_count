#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../common/tokenizer.h"
#include "../common/hashmap.h"
#include "../common/file_reader.h"

#define TOP_K_DEFAULT 25

static double get_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void print_top_k(const hashmap_entry_t *sorted_entries, size_t count, uint64_t total_words, size_t k) {
    if (k > count) {
        k = count;
    }

    printf("\nTop %zu Most Frequent Words:\n", k);
    printf("%-6s %-20s %-15s %-10s\n", "Rank", "Word", "Occurrences", "Frequency");
    printf("------------------------------------------------------\n");

    for (size_t i = 0; i < k; i++) {
        double pct = (total_words > 0) ? ((double)sorted_entries[i].count / (double)total_words) * 100.0 : 0.0;
        printf("%-6zu %-20s %-15llu %6.2f%%\n",
               i + 1,
               sorted_entries[i].word,
               (unsigned long long)sorted_entries[i].count,
               pct);
    }
}

static int export_results_file(const char *output_path, const hashmap_entry_t *sorted_entries, size_t count, uint64_t total_words) {
    FILE *fp = fopen(output_path, "w");
    if (!fp) return 0;

    fprintf(fp, "# Total Words: %llu\n", (unsigned long long)total_words);
    fprintf(fp, "# Unique Words: %zu\n", count);
    fprintf(fp, "rank,word,count,frequency_pct\n");

    for (size_t i = 0; i < count; i++) {
        double pct = (total_words > 0) ? ((double)sorted_entries[i].count / (double)total_words) * 100.0 : 0.0;
        fprintf(fp, "%zu,%s,%llu,%.4f\n",
                i + 1,
                sorted_entries[i].word,
                (unsigned long long)sorted_entries[i].count,
                pct);
    }

    fclose(fp);
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file> [output_file] [top_k]\n", argv[0]);
        return 1;
    }

    const char *filepath = argv[1];
    const char *outpath = (argc >= 3) ? argv[2] : "results/seq_word_count.csv";
    size_t top_k = (argc >= 4) ? (size_t)atoi(argv[3]) : TOP_K_DEFAULT;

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

    size_t active_count = 0;
    hashmap_entry_t *sorted_list = hashmap_collect_entries(map, &active_count);

    if (sorted_list) {
        hashmap_sort_entries(sorted_list, active_count);
        print_top_k(sorted_list, active_count, total_words, top_k);

        if (export_results_file(outpath, sorted_list, active_count, total_words)) {
            printf("\nFull word count saved to: %s\n", outpath);
        }

        free(sorted_list);
    }

    hashmap_destroy(map);
    file_reader_close(reader);

    return 0;
}

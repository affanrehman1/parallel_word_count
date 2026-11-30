#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "../common/tokenizer.h"
#include "../common/hashmap.h"
#include "../common/serialize.h"
#include "mpi_utils.h"

#define TOP_K_DEFAULT 25

static void print_top_k(const hashmap_entry_t *sorted_entries, size_t count, uint64_t total_words, size_t k) {
    if (k > count) {
        k = count;
    }

    printf("\nTop %zu Most Frequent Words (Parallel MPI Output):\n", k);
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
    MPI_Init(&argc, &argv);

    int rank = 0;
    int num_procs = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

    if (argc < 2) {
        if (rank == 0) {
            fprintf(stderr, "Usage: %s <input_file> [output_file] [top_k]\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }

    const char *filepath = argv[1];
    const char *outpath = (argc >= 3) ? argv[2] : "results/mpi_word_count.csv";
    size_t top_k = (argc >= 4) ? (size_t)atoi(argv[3]) : TOP_K_DEFAULT;

    size_t file_size = 0;
    if (rank == 0) {
        file_size = get_file_size(filepath);
    }

    unsigned long long fs_broadcast = (unsigned long long)file_size;
    MPI_Bcast(&fs_broadcast, 1, MPI_UNSIGNED_LONG_LONG, 0, MPI_COMM_WORLD);
    file_size = (size_t)fs_broadcast;

    if (file_size == 0) {
        MPI_Finalize();
        return 1;
    }

    /* Synchronize all processes before starting global benchmark timer */
    MPI_Barrier(MPI_COMM_WORLD);
    double total_start_time = MPI_Wtime();

    FILE *fp = fopen(filepath, "rb");
    if (!fp) {
        fprintf(stderr, "[Rank %d] Error: cannot open '%s'\n", rank, filepath);
        MPI_Finalize();
        return 1;
    }

    size_t adj_start = 0;
    size_t adj_end = 0;
    adjust_chunk_boundaries(fp, file_size, rank, num_procs, &adj_start, &adj_end);

    hashmap_t *local_map = hashmap_create(16384);
    if (!local_map) {
        fprintf(stderr, "[Rank %d] Error: failed to allocate local hashmap\n", rank);
        fclose(fp);
        MPI_Finalize();
        return 1;
    }

    double compute_start = MPI_Wtime();
    uint64_t local_words = process_local_chunk(fp, adj_start, adj_end, local_map);
    double compute_time = MPI_Wtime() - compute_start;
    fclose(fp);

    hashmap_t *global_map = NULL;
    if (rank == 0) {
        global_map = hashmap_create(65536);
    }

    /* Aggregate local dictionaries at root */
    double comm_start = MPI_Wtime();
    mpi_reduce_dictionaries(local_map, global_map, rank, num_procs, 0);
    double comm_time = MPI_Wtime() - comm_start;

    unsigned long long global_total_words = 0;
    unsigned long long local_words_ull = (unsigned long long)local_words;
    MPI_Reduce(&local_words_ull, &global_total_words, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    /* Max compute and communication times across all ranks for performance profiling */
    double max_compute_time = 0.0;
    double max_comm_time = 0.0;
    MPI_Reduce(&compute_time, &max_compute_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&comm_time, &max_comm_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    double total_elapsed = MPI_Wtime() - total_start_time;

    if (rank == 0) {
        printf("\n======================================================\n");
        printf("Execution Summary (MPI Parallel: %d Processes)\n", num_procs);
        printf("======================================================\n");
        printf("  Total words processed       : %llu\n", global_total_words);
        printf("  Unique vocabulary size      : %zu\n", global_map->size);
        printf("  Total elapsed time (T_par)  : %.4f seconds\n", total_elapsed);
        printf("  Max local computation time  : %.4f seconds\n", max_compute_time);
        printf("  Max communication/reduction : %.4f seconds\n", max_comm_time);
        if (total_elapsed > 0.0) {
            printf("  Overall throughput          : %.2f words/sec\n", (double)global_total_words / total_elapsed);
        }

        size_t active_count = 0;
        hashmap_entry_t *sorted_list = hashmap_collect_entries(global_map, &active_count);

        if (sorted_list) {
            hashmap_sort_entries(sorted_list, active_count);
            print_top_k(sorted_list, active_count, global_total_words, top_k);

            if (export_results_file(outpath, sorted_list, active_count, global_total_words)) {
                printf("\nFull word count saved to: %s\n", outpath);
            }

            free(sorted_list);
        }

        hashmap_destroy(global_map);
    }

    hashmap_destroy(local_map);
    MPI_Finalize();
    return 0;
}

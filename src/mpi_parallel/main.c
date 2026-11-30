#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "../common/tokenizer.h"
#include "../common/hashmap.h"
#include "../common/serialize.h"
#include "mpi_utils.h"

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int num_procs = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

    if (argc < 2) {
        if (rank == 0) {
            fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }

    const char *filepath = argv[1];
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

    uint64_t local_words = process_local_chunk(fp, adj_start, adj_end, local_map);
    fclose(fp);

    hashmap_t *global_map = NULL;
    if (rank == 0) {
        global_map = hashmap_create(65536);
    }

    /* Reduce and aggregate all local hash maps into global_map at Rank 0 */
    double reduce_start = MPI_Wtime();
    mpi_reduce_dictionaries(local_map, global_map, rank, num_procs, 0);
    double reduce_elapsed = MPI_Wtime() - reduce_start;

    unsigned long long global_total_words = 0;
    unsigned long long local_words_ull = (unsigned long long)local_words;
    MPI_Reduce(&local_words_ull, &global_total_words, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("\nGlobal Reduction Complete:\n");
        printf("  Total words processed across all ranks : %llu\n", global_total_words);
        printf("  Global unique vocabulary size          : %zu\n", global_map->size);
        printf("  Dictionary reduction communication time: %.4fs\n", reduce_elapsed);

        /* Spot check top word count */
        hashmap_entry_t *top_word = hashmap_get(global_map, "the");
        if (top_word) {
            printf("  Verification spot-check: 'the' count = %llu\n", (unsigned long long)top_word->count);
        }

        hashmap_destroy(global_map);
    }

    hashmap_destroy(local_map);
    MPI_Finalize();
    return 0;
}

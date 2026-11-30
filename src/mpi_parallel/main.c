#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "../common/tokenizer.h"
#include "../common/hashmap.h"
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
    size_t adj_bytes = adjust_chunk_boundaries(fp, file_size, rank, num_procs, &adj_start, &adj_end);

    hashmap_t *local_map = hashmap_create(16384);
    if (!local_map) {
        fprintf(stderr, "[Rank %d] Error: failed to allocate local hashmap\n", rank);
        fclose(fp);
        MPI_Finalize();
        return 1;
    }

    double local_start_time = MPI_Wtime();
    uint64_t local_words = process_local_chunk(fp, adj_start, adj_end, local_map);
    double local_elapsed = MPI_Wtime() - local_start_time;

    fclose(fp);

    printf("[Rank %d/%d] Chunk: [%zu, %zu) (%zu bytes) -> Local Words: %llu, Unique Words: %zu, Time: %.4fs\n",
           rank, num_procs, adj_start, adj_end, adj_bytes,
           (unsigned long long)local_words, local_map->size, local_elapsed);

    /* Sum total words across all processes using MPI_Reduce to verify total count */
    unsigned long long global_total_words = 0;
    unsigned long long local_words_ull = (unsigned long long)local_words;
    MPI_Reduce(&local_words_ull, &global_total_words, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("\nParallel Word Processing Summary:\n");
        printf("  Total words processed across all ranks: %llu\n", global_total_words);
    }

    hashmap_destroy(local_map);
    MPI_Finalize();
    return 0;
}

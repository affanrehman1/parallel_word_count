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

    file_range_t raw_range = calculate_file_range(file_size, rank, num_procs);
    size_t adj_start = 0;
    size_t adj_end = 0;
    size_t adj_bytes = adjust_chunk_boundaries(fp, file_size, rank, num_procs, &adj_start, &adj_end);

    printf("[Rank %d] Raw: [%zu, %zu) -> Adjusted: [%zu, %zu) (%zu bytes)\n",
           rank, raw_range.start_byte, raw_range.end_byte, adj_start, adj_end, adj_bytes);

    fclose(fp);
    MPI_Barrier(MPI_COMM_WORLD);

    if (rank == 0) {
        printf("\nBoundary resolution completed across %d processes.\n", num_procs);
    }

    MPI_Finalize();
    return 0;
}

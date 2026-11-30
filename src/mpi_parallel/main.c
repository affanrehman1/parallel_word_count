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
        if (file_size == 0) {
            fprintf(stderr, "Error: file '%s' is empty or inaccessible\n", filepath);
        }
    }

    /* Broadcast file size to all ranks */
    unsigned long long fs_broadcast = (unsigned long long)file_size;
    MPI_Bcast(&fs_broadcast, 1, MPI_UNSIGNED_LONG_LONG, 0, MPI_COMM_WORLD);
    file_size = (size_t)fs_broadcast;

    if (file_size == 0) {
        MPI_Finalize();
        return 1;
    }

    /* Calculate non-overlapping byte range for this rank */
    file_range_t range = calculate_file_range(file_size, rank, num_procs);

    printf("[Rank %d/%d] Byte Range: [%zu, %zu) -> Chunk Size: %zu bytes\n",
           rank, num_procs, range.start_byte, range.end_byte, range.chunk_bytes);

    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) {
        printf("\nFile partitioned across %d processes successfully.\n", num_procs);
    }

    MPI_Finalize();
    return 0;
}

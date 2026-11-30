#include <stdio.h>
#include <assert.h>
#include "../src/mpi_parallel/mpi_utils.h"

static void test_file_partitioning_even(void) {
    size_t file_size = 1000;
    int num_procs = 4;

    file_range_t r0 = calculate_file_range(file_size, 0, num_procs);
    file_range_t r1 = calculate_file_range(file_size, 1, num_procs);
    file_range_t r2 = calculate_file_range(file_size, 2, num_procs);
    file_range_t r3 = calculate_file_range(file_size, 3, num_procs);

    assert(r0.start_byte == 0 && r0.end_byte == 250 && r0.chunk_bytes == 250);
    assert(r1.start_byte == 250 && r1.end_byte == 500 && r1.chunk_bytes == 250);
    assert(r2.start_byte == 500 && r2.end_byte == 750 && r2.chunk_bytes == 250);
    assert(r3.start_byte == 750 && r3.end_byte == 1000 && r3.chunk_bytes == 250);

    printf("  [PASS] test_file_partitioning_even\n");
}

static void test_file_partitioning_with_remainder(void) {
    size_t file_size = 1003;
    int num_procs = 4;

    file_range_t r0 = calculate_file_range(file_size, 0, num_procs);
    file_range_t r1 = calculate_file_range(file_size, 1, num_procs);
    file_range_t r2 = calculate_file_range(file_size, 2, num_procs);
    file_range_t r3 = calculate_file_range(file_size, 3, num_procs);

    assert(r0.start_byte == 0 && r0.end_byte == 251 && r0.chunk_bytes == 251);
    assert(r1.start_byte == 251 && r1.end_byte == 502 && r1.chunk_bytes == 251);
    assert(r2.start_byte == 502 && r2.end_byte == 753 && r2.chunk_bytes == 251);
    assert(r3.start_byte == 753 && r3.end_byte == 1003 && r3.chunk_bytes == 250);

    size_t total = r0.chunk_bytes + r1.chunk_bytes + r2.chunk_bytes + r3.chunk_bytes;
    assert(total == file_size);

    printf("  [PASS] test_file_partitioning_with_remainder\n");
}

int main(void) {
    printf("Running MPI utils unit tests...\n");
    test_file_partitioning_even();
    test_file_partitioning_with_remainder();
    printf("All MPI utils tests passed successfully.\n");
    return 0;
}

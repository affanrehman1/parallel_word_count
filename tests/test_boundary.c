#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../src/mpi_parallel/mpi_utils.h"

static void test_boundary_adjustment_synthetic(void) {
    const char *test_data = "alpha beta gamma delta epsilon zeta";
    const char *tmp_file = "test_boundary_tmp.txt";

    FILE *fp = fopen(tmp_file, "wb");
    assert(fp != NULL);
    fwrite(test_data, 1, strlen(test_data), fp);
    fclose(fp);

    fp = fopen(tmp_file, "rb");
    assert(fp != NULL);

    size_t file_size = strlen(test_data);
    int num_procs = 2;

    size_t start0 = 0, end0 = 0;
    size_t start1 = 0, end1 = 0;

    size_t bytes0 = adjust_chunk_boundaries(fp, file_size, 0, num_procs, &start0, &end0);
    size_t bytes1 = adjust_chunk_boundaries(fp, file_size, 1, num_procs, &start1, &end1);

    fclose(fp);
    remove(tmp_file);

    /* Verify continuous word capture without cutting words */
    assert(start0 == 0);
    assert(end0 == start1);
    assert(end1 == file_size);
    assert(bytes0 + bytes1 == file_size);

    printf("  [PASS] test_boundary_adjustment_synthetic\n");
}

int main(void) {
    printf("Running boundary resolution tests...\n");
    test_boundary_adjustment_synthetic();
    printf("All boundary resolution tests passed.\n");
    return 0;
}

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "../src/common/hashmap.h"
#include "../src/common/serialize.h"

static void test_serialize_deserialize_roundtrip(void) {
    hashmap_t *map_src = hashmap_create(16);
    hashmap_add(map_src, "parallel", 100);
    hashmap_add(map_src, "distributed", 250);
    hashmap_add(map_src, "computing", 500);

    size_t out_bytes = 0;
    size_t out_count = 0;
    char *buffer = hashmap_serialize(map_src, &out_bytes, &out_count);

    assert(buffer != NULL);
    assert(out_count == 3);
    assert(out_bytes > 0);

    hashmap_t *map_dst = hashmap_create(16);
    assert(hashmap_deserialize_and_merge(map_dst, buffer, out_bytes) == 1);
    assert(map_dst->size == 3);

    assert(hashmap_get(map_dst, "parallel")->count == 100);
    assert(hashmap_get(map_dst, "distributed")->count == 250);
    assert(hashmap_get(map_dst, "computing")->count == 500);

    /* Test merging additional duplicate entries */
    assert(hashmap_deserialize_and_merge(map_dst, buffer, out_bytes) == 1);
    assert(map_dst->size == 3);
    assert(hashmap_get(map_dst, "parallel")->count == 200);
    assert(hashmap_get(map_dst, "distributed")->count == 500);
    assert(hashmap_get(map_dst, "computing")->count == 1000);

    free(buffer);
    hashmap_destroy(map_src);
    hashmap_destroy(map_dst);

    printf("  [PASS] test_serialize_deserialize_roundtrip\n");
}

int main(void) {
    printf("Running serialization unit tests...\n");
    test_serialize_deserialize_roundtrip();
    printf("All serialization tests passed successfully.\n");
    return 0;
}

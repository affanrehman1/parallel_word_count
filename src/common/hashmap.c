#include "hashmap.h"
#include <stdlib.h>
#include <string.h>

#define FNV_OFFSET_BASIS 14695981039346656037ULL
#define FNV_PRIME        1099511628211ULL
#define LOAD_FACTOR_NUM  7
#define LOAD_FACTOR_DEN  10

uint64_t hash_string(const char *str) {
    uint64_t hash = FNV_OFFSET_BASIS;
    while (*str) {
        hash ^= (uint64_t)(unsigned char)(*str++);
        hash *= FNV_PRIME;
    }
    return hash;
}

hashmap_t *hashmap_create(size_t initial_capacity) {
    if (initial_capacity < 16) {
        initial_capacity = 16;
    }

    hashmap_t *map = (hashmap_t *)malloc(sizeof(hashmap_t));
    if (!map) return NULL;

    map->entries = (hashmap_entry_t *)calloc(initial_capacity, sizeof(hashmap_entry_t));
    if (!map->entries) {
        free(map);
        return NULL;
    }

    map->capacity = initial_capacity;
    map->size = 0;
    return map;
}

void hashmap_destroy(hashmap_t *map) {
    if (!map) return;
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->entries[i].word) {
            free(map->entries[i].word);
        }
    }
    free(map->entries);
    free(map);
}

static int hashmap_resize(hashmap_t *map, size_t new_capacity) {
    hashmap_entry_t *new_entries = (hashmap_entry_t *)calloc(new_capacity, sizeof(hashmap_entry_t));
    if (!new_entries) return 0;

    /* Rehash active entries into new bucket array */
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->entries[i].word) {
            uint64_t hash = hash_string(map->entries[i].word);
            size_t idx = (size_t)(hash % new_capacity);

            while (new_entries[idx].word != NULL) {
                idx = (idx + 1) % new_capacity;
            }

            new_entries[idx] = map->entries[i];
        }
    }

    free(map->entries);
    map->entries = new_entries;
    map->capacity = new_capacity;
    return 1;
}

int hashmap_add(hashmap_t *map, const char *word, uint64_t count) {
    if (!map || !word || count == 0) return 0;

    /* Resize when load factor exceeds threshold */
    if ((map->size + 1) * LOAD_FACTOR_DEN > map->capacity * LOAD_FACTOR_NUM) {
        if (!hashmap_resize(map, map->capacity * 2)) {
            return 0;
        }
    }

    uint64_t hash = hash_string(word);
    size_t idx = (size_t)(hash % map->capacity);

    /* Linear probe for matching key or empty slot */
    while (map->entries[idx].word != NULL) {
        if (strcmp(map->entries[idx].word, word) == 0) {
            map->entries[idx].count += count;
            return 1;
        }
        idx = (idx + 1) % map->capacity;
    }

    map->entries[idx].word = strdup(word);
    if (!map->entries[idx].word) return 0;

    map->entries[idx].count = count;
    map->size++;
    return 1;
}

int hashmap_increment(hashmap_t *map, const char *word) {
    return hashmap_add(map, word, 1);
}

hashmap_entry_t *hashmap_get(const hashmap_t *map, const char *word) {
    if (!map || !word || map->size == 0) return NULL;

    uint64_t hash = hash_string(word);
    size_t idx = (size_t)(hash % map->capacity);
    size_t start_idx = idx;

    while (map->entries[idx].word != NULL) {
        if (strcmp(map->entries[idx].word, word) == 0) {
            return &map->entries[idx];
        }
        idx = (idx + 1) % map->capacity;
        if (idx == start_idx) break;
    }

    return NULL;
}

#define _POSIX_C_SOURCE 200809L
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

    if ((map->size + 1) * LOAD_FACTOR_DEN > map->capacity * LOAD_FACTOR_NUM) {
        if (!hashmap_resize(map, map->capacity * 2)) {
            return 0;
        }
    }

    uint64_t hash = hash_string(word);
    size_t idx = (size_t)(hash % map->capacity);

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

hashmap_entry_t *hashmap_collect_entries(const hashmap_t *map, size_t *out_count) {
    if (!map || map->size == 0) {
        *out_count = 0;
        return NULL;
    }

    hashmap_entry_t *list = (hashmap_entry_t *)malloc(map->size * sizeof(hashmap_entry_t));
    if (!list) return NULL;

    size_t count = 0;
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->entries[i].word != NULL) {
            list[count++] = map->entries[i];
        }
    }

    *out_count = count;
    return list;
}

static int compare_entries(const void *a, const void *b) {
    const hashmap_entry_t *entry_a = (const hashmap_entry_t *)a;
    const hashmap_entry_t *entry_b = (const hashmap_entry_t *)b;

    /* Primary key: count descending */
    if (entry_a->count < entry_b->count) return 1;
    if (entry_a->count > entry_b->count) return -1;

    /* Secondary key: word ascending */
    return strcmp(entry_a->word, entry_b->word);
}

void hashmap_sort_entries(hashmap_entry_t *entries, size_t count) {
    if (!entries || count < 2) return;
    qsort(entries, count, sizeof(hashmap_entry_t), compare_entries);
}

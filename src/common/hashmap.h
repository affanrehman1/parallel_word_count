#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char *word;
    uint64_t count;
} hashmap_entry_t;

typedef struct {
    hashmap_entry_t *entries;
    size_t capacity;
    size_t size;
} hashmap_t;

hashmap_t *hashmap_create(size_t initial_capacity);
void hashmap_destroy(hashmap_t *map);

/* Increments word count by 1 if present; inserts with count=1 otherwise */
int hashmap_increment(hashmap_t *map, const char *word);

/* Increments word count by a specified delta (used when merging counts in MPI) */
int hashmap_add(hashmap_t *map, const char *word, uint64_t count);

/* Returns pointer to entry, or NULL if not found */
hashmap_entry_t *hashmap_get(const hashmap_t *map, const char *word);

uint64_t hash_string(const char *str);

#endif /* HASHMAP_H */

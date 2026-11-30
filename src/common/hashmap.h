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

/* Increment count for word by 1 (insert if not present) */
int hashmap_increment(hashmap_t *map, const char *word);

/* Add delta to word count (used for distributed reduction) */
int hashmap_add(hashmap_t *map, const char *word, uint64_t count);

/* Lookup entry by word; returns NULL if not found */
hashmap_entry_t *hashmap_get(const hashmap_t *map, const char *word);

/* FNV-1a 64-bit string hash */
uint64_t hash_string(const char *str);

#endif /* HASHMAP_H */

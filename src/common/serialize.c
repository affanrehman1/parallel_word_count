#include "serialize.h"
#include <stdlib.h>
#include <string.h>

char *hashmap_serialize(const hashmap_t *map, size_t *out_bytes, size_t *out_count) {
    if (!map || !out_bytes || !out_count) return NULL;

    *out_bytes = 0;
    *out_count = map->size;

    if (map->size == 0) {
        return NULL;
    }

    /* Calculate exact buffer capacity needed */
    size_t total_capacity = 0;
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->entries[i].word != NULL) {
            size_t wlen = strlen(map->entries[i].word);
            total_capacity += sizeof(uint16_t) + wlen + sizeof(uint64_t);
        }
    }

    char *buf = (char *)malloc(total_capacity);
    if (!buf) return NULL;

    size_t offset = 0;
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->entries[i].word != NULL) {
            uint16_t wlen = (uint16_t)strlen(map->entries[i].word);
            uint64_t count = map->entries[i].count;

            memcpy(buf + offset, &wlen, sizeof(uint16_t));
            offset += sizeof(uint16_t);

            memcpy(buf + offset, map->entries[i].word, wlen);
            offset += wlen;

            memcpy(buf + offset, &count, sizeof(uint64_t));
            offset += sizeof(uint64_t);
        }
    }

    *out_bytes = offset;
    return buf;
}

int hashmap_deserialize_and_merge(hashmap_t *target_map, const char *buffer, size_t buffer_len) {
    if (!target_map || !buffer || buffer_len == 0) return 0;

    size_t offset = 0;
    char temp_word[MAX_WORD_LEN];

    while (offset < buffer_len) {
        if (offset + sizeof(uint16_t) > buffer_len) return 0;
        uint16_t wlen = 0;
        memcpy(&wlen, buffer + offset, sizeof(uint16_t));
        offset += sizeof(uint16_t);

        if (offset + wlen + sizeof(uint64_t) > buffer_len) return 0;
        if (wlen >= MAX_WORD_LEN) return 0;

        memcpy(temp_word, buffer + offset, wlen);
        temp_word[wlen] = '\0';
        offset += wlen;

        uint64_t count = 0;
        memcpy(&count, buffer + offset, sizeof(uint64_t));
        offset += sizeof(uint64_t);

        if (!hashmap_add(target_map, temp_word, count)) {
            return 0;
        }
    }

    return 1;
}

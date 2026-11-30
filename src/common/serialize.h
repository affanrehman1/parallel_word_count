#ifndef SERIALIZE_H
#define SERIALIZE_H

#include <stddef.h>
#include <stdint.h>
#include "hashmap.h"
#include "tokenizer.h"

/* Serializes a hashmap into a contiguous byte buffer.
 * Format per entry: [uint16_t word_len][char word[]][uint64_t count]
 * Returns allocated buffer (caller frees), total bytes in *out_bytes, and entry count in *out_count. */
char *hashmap_serialize(const hashmap_t *map, size_t *out_bytes, size_t *out_count);

/* Deserializes a byte buffer and merges entries into target_map using hashmap_add */
int hashmap_deserialize_and_merge(hashmap_t *target_map, const char *buffer, size_t buffer_len);

#endif /* SERIALIZE_H */

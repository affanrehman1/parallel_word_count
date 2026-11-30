#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../src/common/tokenizer.h"
#include "../src/common/hashmap.h"

static void test_tokenizer_basic(void) {
    const char *text = "Hello, World! 123 hello.";
    tokenizer_t tok;
    tokenizer_init(&tok, text, strlen(text));

    char word[MAX_WORD_LEN];

    assert(tokenizer_next(&tok, word) == 1);
    assert(strcmp(word, "hello") == 0);

    assert(tokenizer_next(&tok, word) == 1);
    assert(strcmp(word, "world") == 0);

    assert(tokenizer_next(&tok, word) == 1);
    assert(strcmp(word, "123") == 0);

    assert(tokenizer_next(&tok, word) == 1);
    assert(strcmp(word, "hello") == 0);

    assert(tokenizer_next(&tok, word) == 0);
    printf("  [PASS] test_tokenizer_basic\n");
}

static void test_tokenizer_edge_cases(void) {
    const char *empty = "";
    tokenizer_t tok;
    tokenizer_init(&tok, empty, 0);
    char word[MAX_WORD_LEN];
    assert(tokenizer_next(&tok, word) == 0);

    const char *symbols = "!@#$%^&*()_+-=[]{}|;':,.<>/?`~ \t\n";
    tokenizer_init(&tok, symbols, strlen(symbols));
    assert(tokenizer_next(&tok, word) == 0);

    const char *spaced = "   leading   and   trailing   ";
    tokenizer_init(&tok, spaced, strlen(spaced));
    assert(tokenizer_next(&tok, word) == 1 && strcmp(word, "leading") == 0);
    assert(tokenizer_next(&tok, word) == 1 && strcmp(word, "and") == 0);
    assert(tokenizer_next(&tok, word) == 1 && strcmp(word, "trailing") == 0);
    assert(tokenizer_next(&tok, word) == 0);

    printf("  [PASS] test_tokenizer_edge_cases\n");
}

static void test_hashmap_insert_and_lookup(void) {
    hashmap_t *map = hashmap_create(16);
    assert(map != NULL);
    assert(map->size == 0);

    assert(hashmap_increment(map, "apple") == 1);
    assert(hashmap_increment(map, "banana") == 1);
    assert(hashmap_increment(map, "apple") == 1);

    assert(map->size == 2);

    hashmap_entry_t *e1 = hashmap_get(map, "apple");
    assert(e1 != NULL);
    assert(e1->count == 2);

    hashmap_entry_t *e2 = hashmap_get(map, "banana");
    assert(e2 != NULL);
    assert(e2->count == 1);

    hashmap_entry_t *e3 = hashmap_get(map, "orange");
    assert(e3 == NULL);

    hashmap_destroy(map);
    printf("  [PASS] test_hashmap_insert_and_lookup\n");
}

static void test_hashmap_add_custom_count(void) {
    hashmap_t *map = hashmap_create(16);

    assert(hashmap_add(map, "data", 500) == 1);
    assert(hashmap_add(map, "data", 250) == 1);

    hashmap_entry_t *entry = hashmap_get(map, "data");
    assert(entry != NULL);
    assert(entry->count == 750);

    hashmap_destroy(map);
    printf("  [PASS] test_hashmap_add_custom_count\n");
}

static void test_hashmap_dynamic_resize(void) {
    hashmap_t *map = hashmap_create(16);
    char key[32];

    for (int i = 0; i < 100; i++) {
        snprintf(key, sizeof(key), "word%03d", i);
        assert(hashmap_increment(map, key) == 1);
    }

    assert(map->size == 100);
    assert(map->capacity >= 128);

    for (int i = 0; i < 100; i++) {
        snprintf(key, sizeof(key), "word%03d", i);
        hashmap_entry_t *entry = hashmap_get(map, key);
        assert(entry != NULL);
        assert(entry->count == 1);
    }

    hashmap_destroy(map);
    printf("  [PASS] test_hashmap_dynamic_resize\n");
}

static void test_tokenizer_hashmap_integration(void) {
    const char *corpus = "to be or not to be that is the question";
    tokenizer_t tok;
    tokenizer_init(&tok, corpus, strlen(corpus));

    hashmap_t *map = hashmap_create(16);
    char word[MAX_WORD_LEN];

    while (tokenizer_next(&tok, word)) {
        hashmap_increment(map, word);
    }

    assert(hashmap_get(map, "to")->count == 2);
    assert(hashmap_get(map, "be")->count == 2);
    assert(hashmap_get(map, "or")->count == 1);
    assert(hashmap_get(map, "not")->count == 1);
    assert(hashmap_get(map, "that")->count == 1);
    assert(hashmap_get(map, "is")->count == 1);
    assert(hashmap_get(map, "the")->count == 1);
    assert(hashmap_get(map, "question")->count == 1);
    assert(map->size == 8);

    hashmap_destroy(map);
    printf("  [PASS] test_tokenizer_hashmap_integration\n");
}

int main(void) {
    printf("Running unit tests...\n");
    test_tokenizer_basic();
    test_tokenizer_edge_cases();
    test_hashmap_insert_and_lookup();
    test_hashmap_add_custom_count();
    test_hashmap_dynamic_resize();
    test_tokenizer_hashmap_integration();
    printf("All unit tests passed successfully.\n");
    return 0;
}

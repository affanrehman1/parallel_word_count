#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>

#define MAX_WORD_LEN 256

typedef struct {
    const char *buffer;
    size_t length;
    size_t pos;
} tokenizer_t;

void tokenizer_init(tokenizer_t *tok, const char *buffer, size_t length);
int tokenizer_next(tokenizer_t *tok, char *out_word);
int is_word_char(char c);
char to_lower(char c);

#endif /* TOKENIZER_H */

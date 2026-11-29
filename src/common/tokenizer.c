#include "tokenizer.h"

void tokenizer_init(tokenizer_t *tok, const char *buffer, size_t length) {
    tok->buffer = buffer;
    tok->length = length;
    tok->pos = 0;
}

int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9');
}

char to_lower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + 32);
    }
    return c;
}

int tokenizer_next(tokenizer_t *tok, char *out_word) {
    /* Advance past delimiters */
    while (tok->pos < tok->length && !is_word_char(tok->buffer[tok->pos])) {
        tok->pos++;
    }

    if (tok->pos >= tok->length) {
        return 0;
    }

    /* Extract and normalize alphanumeric token */
    size_t len = 0;
    while (tok->pos < tok->length && is_word_char(tok->buffer[tok->pos])) {
        if (len < MAX_WORD_LEN - 1) {
            out_word[len++] = to_lower(tok->buffer[tok->pos]);
        }
        tok->pos++;
    }

    out_word[len] = '\0';
    return 1;
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "adopt.h"

typedef struct {
    const char *word;
    size_t at;
    size_t size;
    int64_t value;
    const char *text;
} adopt_word_t;

static const adopt_in_t ADOPT_IN = {
    .block_len = 2 * ADOPT_PAGE, .guard = 64 << 20,
    .params = { BACKEND_I32, BACKEND_I64 }, .param_count = 2,
    .module = "bridge", .field = "ping", .store_field = "block",
    .store_imports = 1, .stray = "stray", .timed = "init", .cleared = 0,
    .copy_ran = 0, .copy_module = MODULE_DIR "/copy-grow.wasm"
};

static const adopt_word_t ADOPT_WORDS[] = {
    { "one-page", offsetof(adopt_in_t, block_len), 8, ADOPT_PAGE, nullptr },
    { "spin", offsetof(adopt_in_t, timed), sizeof(char *), 0, "spin" },
    { "cleared", offsetof(adopt_in_t, cleared), 4, 4, nullptr },
    { "copy-ran", offsetof(adopt_in_t, copy_ran), 4, 1, nullptr },
    { "copy-hidden", offsetof(adopt_in_t, copy_module), sizeof(char *), 0,
        MODULE_DIR "/copy-hidden.wasm" }
};

constexpr size_t ADOPT_WORD_COUNT = sizeof(ADOPT_WORDS) / sizeof(*ADOPT_WORDS);

void adopt_set_input(adopt_t *t, const char *word)
{
    const adopt_word_t *w = ADOPT_WORDS;
    const void *from;

    t->in = ADOPT_IN;
    while (w < ADOPT_WORDS + ADOPT_WORD_COUNT && strcmp(w->word, word))
        w++;
    if (w == ADOPT_WORDS + ADOPT_WORD_COUNT)
        return;
    from = w->text ? (const void *)&w->text : (const void *)&w->value;
    memcpy((char *)&t->in + w->at, from, w->size);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The backend of a rule row: bridge_wasm, the cut build bridge_wasm_cut with
** no cut, or the name of a cut, which the cut build chooses by its setting
** cut, after the other settings: tests/cuts/wasm_cut.c.
*/
#ifndef TESTS_RULES_CUT_BACKEND_H
    #define TESTS_RULES_CUT_BACKEND_H

    #include <string.h>

    #include "bridge_backend.h"

/* The build of the word: bridge_wasm, or the cut build. */
static inline const char *cut_build(const char *word)
{
    return (strcmp(word, "bridge_wasm") ? "bridge_wasm_cut" : "bridge_wasm");
}

/* The cut of the word, or none. */
static inline const char *cut_of(const char *word)
{
    if (!strcmp(word, "bridge_wasm") || !strcmp(word, "bridge_wasm_cut"))
        return (nullptr);
    return (word);
}

/* Copies the settings, and adds the setting of the cut last. It gives the
** count. The output has room for 1 more setting than the input. */
static inline uint32_t cut_settings(const backend_setting_t *in,
    uint32_t count, const char *cut, backend_setting_t *out)
{
    memcpy(out, in, count * sizeof(*in));
    if (!cut)
        return (count);
    out[count] = (backend_setting_t){ .key = "cut", .kind = BACKEND_STRING,
        .v = { .s = cut } };
    return (count + 1);
}

#endif

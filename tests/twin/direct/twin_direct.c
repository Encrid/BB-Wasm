/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_abi.h"
#include "rows.h"
#include "twin_direct.h"
#include "twin_gen.h"

backend_instance_t *twin_lend(twin_direct_t *t, const char *field,
    uint32_t size, backend_err_t *err)
{
    backend_memory_import_t memory = { "bridge", field, t->memory };

    memcpy(t->block + offsetof(bridge_header_t, size), &size, sizeof(size));
    return (t->api.instance_create(t->module, &memory, 1, err));
}

static void row(twin_direct_t *t, const char *mode)
{
    backend_err_t err = {};
    bool bare = !strcmp(mode, "private-none");
    uint32_t size = bare || !strcmp(mode, "private-one") ? 148u
        : (uint32_t)atoi(mode + 7);
    backend_instance_t *i = twin_lend(t, bare ? "shared" : BRIDGE_PRIVATE,
        size, &err);

    printf("%s: %s\n", mode, i ? "made" : err.text);
    if (i)
        t->api.instance_destroy(i);
}

/*
** Gives twin-check 2 memories of one bad input K of given-K, with a header of
** 148 bytes, or of 200 for input 6. The order of the refusals: the header
** first, then, memory by memory, a null one, another namespace, and a second
** one. With a g after K, each memory is good, and the instance is made. The
** line names given-K in both, so a false fails only on the text of the backend.
*/
static void given(twin_direct_t *t, const char *mode)
{
    backend_err_t err = {};
    uint32_t k = (uint32_t)atoi(mode + 6);
    bool good = mode[strlen(mode) - 1] == 'g';
    backend_memory_t *m = t->memory;
    const char *ns = good ? "bridge" : "other";
    const char *again = good ? "shared" : BRIDGE_PRIVATE;
    const backend_memory_import_t sets[6][2] = {
        { { "bridge", "shared", good ? m : nullptr },
            { "bridge", BRIDGE_PRIVATE, m } },
        { { "bridge", "shared", m },
            { "bridge", BRIDGE_PRIVATE, good ? m : nullptr } },
        { { ns, BRIDGE_PRIVATE, m }, { "bridge", "shared", m } },
        { { ns, BRIDGE_PRIVATE, m }, { "bridge", again, m } },
        { { "bridge", BRIDGE_PRIVATE, m }, { "bridge", again, m } },
        { { ns, BRIDGE_PRIVATE, m }, { "bridge", again, m } },
    };
    uint32_t size = k == 6 && !good ? 200u : 148u;
    backend_instance_t *i = nullptr;

    if (k < 1 || k > 6) {
        printf("%s: no such input\n", mode);
        return;
    }
    memcpy(t->block + offsetof(bridge_header_t, size), &size, sizeof(size));
    i = t->api.instance_create(t->module, sets[k - 1], 2, &err);
    printf("given-%u: %s\n", k, i ? "made" : err.text);
    if (i)
        t->api.instance_destroy(i);
}

static const uint32_t DIRECT_SIZES[14] = { 0, 4, 136, 144, 147, 148, 149, 150,
    151, 152, 153, 156, 200, 0xFFFF'FFFFu };

/*
** Gives the text that the rule gives for a refused instance: a header of 148
** or 152 bytes in a private memory is made, and each other one is refused.
*/
static bool header_rule(bool lent, uint32_t size, char *text, size_t room)
{
    if (!lent)
        snprintf(text, room, "the instance has no private memory, so it has "
            "no header");
    else if (size != 148 && size != 152)
        snprintf(text, room, "the header has %u bytes, and this backend knows "
            "only a header of 148 or 152", size);
    return (lent && (size == 148 || size == 152));
}

static bool gen_one(twin_direct_t *t, uint64_t *s, uint64_t seed, uint32_t i)
{
    backend_err_t err = {};
    char want[sizeof(err.text)] = "";
    bool lent = twin_gen_next(s) % 4 != 0;
    uint32_t k = twin_gen_next(s) % 15;
    uint32_t size = k < 14 ? DIRECT_SIZES[k] : twin_gen_next(s);
    bool rule = header_rule(lent, size, want, sizeof(want));
    backend_instance_t *made = twin_lend(t, lent ? BRIDGE_PRIVATE : "shared",
        size, &err);
    bool held = rule == (made != nullptr) && (made || !strcmp(err.text, want));

    if (made)
        t->api.instance_destroy(made);
    if (!held)
        printf("seed %llu instance %u: private %d, header %u: the rule says "
            "'%s', the backend says '%s'\n", (unsigned long long)seed, i, lent,
            size, rule ? "made" : want, made ? "made" : err.text);
    return (held);
}

/*
** The rule of the headers, for each instance that the seed gives: a backend
** makes it only with a private memory whose header has 148 or 152 bytes, and
** else refuses it with the text of header_rule.
*/
static void gen(twin_direct_t *t, uint64_t seed)
{
    uint64_t s = seed;
    uint32_t held = 0;

    for (uint32_t i = 0; i < TWIN_DIRECT_GEN; i++)
        held += gen_one(t, &s, seed, i);
    printf("the header rule %s for seed %llu: %u instances\n",
        held == TWIN_DIRECT_GEN ? "held" : "failed",
        (unsigned long long)seed, TWIN_DIRECT_GEN);
}

/*
** A mode gen-S runs the header rule of seed S, and a mode slice-S runs the
** bound rule of seed S. A b after the seed drops the check of the rule. A
** mode given-K gives the memories of one input: given.
*/
static int run(int argc, char **argv)
{
    twin_direct_t t = {};
    backend_err_t err = {};
    bool slices = argc > 1 && !strncmp(argv[1], "slice-", 6);
    bool gens = argc > 1 && !strncmp(argv[1], "gen-", 4);
    char *end = argv[argc > 1];
    uint64_t seed = slices || gens ? strtoull(strchr(argv[1], '-') + 1, &end,
        10) : 0;
    twin_use_t use = (twin_use_t)((slices ? TWIN_SLICES : TWIN_HEADERS)
        + (*end == 'b'));

    if (argc < 2 || twin_direct_open(&t, use, &err))
        return (printf("FAIL: %s\n", err.text), 1);
    if (slices)
        twin_bound(&t, seed);
    else if (seed)
        gen(&t, seed);
    else if (!strncmp(argv[1], "given-", 6))
        given(&t, argv[1]);
    else
        row(&t, argv[1]);
    twin_direct_close(&t);
    return (0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the copy that bridge_copy_given makes in a module holds each given
** setting, with its key, kind and value, and the count of the settings.
** Usage: given-rules <seeds>, then 1 row a line on the input: the name of the
** module to load, wgiven-sum or a module of a cut.
** For each seed, 1 load for each kind of the last setting (no setting, a
** value, a text, a list of integers, a list of texts, an empty list of texts)
** with 0 to 7 settings of each kind before it. The module wgiven_sum says the
** count and 1 sum of its copy, and the rule makes the same sum of the source.
** Each kind of the last setting, each kind of a setting and the empty text
** must be reached across the seeds, else the rule fails. A module built with
** a check of bridge_copy_given cut out must fail by this claim.
** The module also copies into a room 1 byte short of the size, which must copy
** nothing, and into a room of the size, which must copy all. And it finds each
** setting by its key with bridge_find_given, which must give that setting.
*/
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "memo.h"
#include "rows.h"

constexpr uint32_t RULE_MOST = 8;

enum rule_last : uint8_t {
    LAST_NONE = 0,
    LAST_VALUE,
    LAST_TEXT,
    LAST_INTS,
    LAST_TEXTS,
    LAST_EMPTY,
    LAST_COUNT
};

enum rule_reach : uint8_t {
    REACH_BOOL = LAST_COUNT,
    REACH_INT,
    REACH_FLOAT,
    REACH_STRING,
    REACH_LIST,
    REACH_EMPTY_TEXT,
    REACH_SHORT,
    REACH_FIND_MANY,
    REACH_COUNT
};

static const char *const RULE_REACH_NAMES[REACH_COUNT] = {
    "last-none", "last-value", "last-text", "last-ints", "last-texts",
    "last-empty", "bool", "int", "float", "text", "list", "empty-text",
    "short-room", "find-among-many"
};

static uint32_t rule_reach[REACH_COUNT];

typedef struct {
    bool heard;
    uint32_t count;
    uint32_t sum;
    bool short_heard;
    uint32_t short_count;
    bool found_heard;
    uint32_t found;
} rule_heard_t;

typedef struct {
    bridge_setting_t s[RULE_MOST];
    bridge_setting_list_t l[RULE_MOST];
    bridge_value_t items[RULE_MOST][4];
    char keys[RULE_MOST][8];
    char texts[RULE_MOST][5][12];
    uint32_t count;
} rule_input_t;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static uint32_t mix(uint32_t h, const void *p, uint32_t len)
{
    const uint8_t *b = p;

    for (uint32_t i = 0; i < len; i++)
        h = (h ^ b[i]) * 16777619u;
    return (h);
}

static uint32_t mix_text(uint32_t h, const char *s)
{
    uint32_t len = (uint32_t)strlen(s);

    h = mix(h, &len, 4);
    return (mix(h, s, len));
}

static const char *make_text(uint64_t *x, char *to)
{
    uint32_t len = (uint32_t)(next(x) % 11);

    for (uint32_t i = 0; i < len; i++)
        to[i] = (char)('a' + next(x) % 26);
    to[len] = 0;
    rule_reach[REACH_EMPTY_TEXT] += len == 0;
    return (to);
}

/* A list of the item kind, with count items, or a count from the seed. */
static void make_list(uint64_t *x, rule_input_t *in, uint32_t k,
    enum bridge_setting_kind item, int count)
{
    bridge_setting_list_t *l = &in->l[k];

    l->item = item;
    l->count = count < 0 ? (uint32_t)(next(x) % 5) : (uint32_t)count;
    l->items = in->items[k];
    for (uint32_t i = 0; i < l->count; i++) {
        if (l->item == BRIDGE_INT)
            in->items[k][i].i = (int64_t)next(x);
        else
            in->items[k][i].s = make_text(x, in->texts[k][i]);
    }
    in->s[k].v.l = l;
}

static void make_one(uint64_t *x, rule_input_t *in, uint32_t k,
    enum bridge_setting_kind kind)
{
    snprintf(in->keys[k], sizeof(in->keys[k]), "k%u", k);
    in->s[k].key = in->keys[k];
    in->s[k].kind = kind;
    rule_reach[REACH_BOOL + kind - BRIDGE_BOOL]++;
    if (kind == BRIDGE_BOOL)
        in->s[k].v.b = next(x) % 2;
    if (kind == BRIDGE_INT)
        in->s[k].v.i = (int64_t)next(x);
    if (kind == BRIDGE_FLOAT)
        in->s[k].v.f = (double)(int32_t)next(x) / 64.0;
    if (kind == BRIDGE_STRING)
        in->s[k].v.s = make_text(x, in->texts[k][4]);
    if (kind == BRIDGE_LIST)
        make_list(x, in, k, next(x) % 2 ? BRIDGE_INT : BRIDGE_STRING, -1);
}

/* Settings before the last of their kinds from the seed, then the last. */
static void make_input(uint64_t *x, rule_input_t *in, enum rule_last last)
{
    static const enum bridge_setting_kind values[3] = { BRIDGE_BOOL,
        BRIDGE_INT, BRIDGE_FLOAT };
    uint32_t k = 0;

    *in = (rule_input_t){ .count = last == LAST_NONE ? 0
        : 1 + (uint32_t)(next(x) % RULE_MOST) };
    rule_reach[last]++;
    while (k + 1 < in->count) {
        make_one(x, in, k, (enum bridge_setting_kind)(BRIDGE_BOOL
            + next(x) % 5));
        k++;
    }
    if (last == LAST_VALUE)
        make_one(x, in, k, values[next(x) % 3]);
    if (last == LAST_TEXT)
        make_one(x, in, k, BRIDGE_STRING);
    if (last >= LAST_INTS) {
        make_one(x, in, k, BRIDGE_LIST);
        make_list(x, in, k, last == LAST_INTS ? BRIDGE_INT : BRIDGE_STRING,
            last == LAST_EMPTY ? 0 : 1 + (int)(next(x) % 4));
    }
}

static uint32_t sum_one(uint32_t h, const bridge_setting_t *s)
{
    uint32_t kind = s->kind;
    uint64_t b = s->v.b;

    h = mix(h, s->key, (uint32_t)strlen(s->key));
    h = mix(h, &kind, 4);
    if (kind == BRIDGE_STRING)
        return (mix_text(h, s->v.s));
    if (kind == BRIDGE_BOOL)
        return (mix(h, &b, 8));
    if (kind != BRIDGE_LIST)
        return (mix(h, &s->v, 8));
    kind = s->v.l->item;
    h = mix(h, &kind, 4);
    h = mix(h, &s->v.l->count, 4);
    for (uint32_t i = 0; i < s->v.l->count; i++)
        h = kind == BRIDGE_STRING ? mix_text(h, s->v.l->items[i].s)
            : mix(h, &s->v.l->items[i], 8);
    return (h);
}

static void hear(void *ud, const bridge_record_t *r)
{
    rule_heard_t *got = ud;

    if (r->len == 3 && !memcmp(r->text, "sum", 3)) {
        got->heard = true;
        got->count = r->arg[0];
        got->sum = r->arg[1];
    }
    if (r->len == 5 && !memcmp(r->text, "short", 5)) {
        got->short_heard = true;
        got->short_count = r->arg[0];
    }
    if (r->len == 5 && !memcmp(r->text, "found", 5)) {
        got->found_heard = true;
        got->found = r->arg[0];
    }
}

static int check_load(host_t *h, const char *module, uint64_t seed,
    const rule_input_t *in)
{
    rule_heard_t got = {};
    bridge_artifact_t a;
    uint32_t want = 2166136261u;
    bridge_world_t *w = bridge_create(&h->cfg, hear, &got);

    for (uint32_t k = 0; k < in->count; k++)
        want = sum_one(want, &in->s[k]);
    if (!w)
        return (memo_say("seed %llu: bridge_create refused\n",
            (unsigned long long)seed), 1);
    host_state_wasm(&a, "give:sum@0.1.0", module);
    a.cfg.settings = in->s;
    a.cfg.setting_count = in->count;
    (void)bridge_load(w, &a);
    (void)bridge_destroy(w);
    if (!got.heard || got.count != in->count || got.sum != want)
        return (memo_say("seed %llu: the copy differs from the source (count %u "
            "of %u, sum %08x, want %08x)\n", (unsigned long long)seed,
            got.count, in->count, got.sum, want), 1);
    if (in->count && (!got.short_heard || got.short_count))
        return (memo_say("seed %llu: a copy into a room 1 byte short copied %u "
            "settings, and not 0\n", (unsigned long long)seed,
            got.short_count), 1);
    if (!got.found_heard || got.found != in->count)
        return (memo_say("seed %llu: bridge_find_given found %u of %u settings "
            "by their keys\n", (unsigned long long)seed, got.found,
            in->count), 1);
    rule_reach[REACH_SHORT] += in->count > 0;
    rule_reach[REACH_FIND_MANY] += in->count > 1;
    return (0);
}

static int check_seed(host_t *h, const char *module, uint64_t seed)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15ull | 1u;
    rule_input_t in;
    int bad = 0;

    for (int last = 0; last < LAST_COUNT && !bad; last++) {
        make_input(&x, &in, (enum rule_last)last);
        bad = check_load(h, module, seed, &in);
    }
    return (bad);
}

static int reached(const uint32_t *reach)
{
    int missed = 0;

    memo_say("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        memo_say(" %s %u", RULE_REACH_NAMES[r], reach[r]);
    memo_say("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            memo_say("the seeds did not reach %s\n", RULE_REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static host_t rule_host;
static const char *rule_seeds;

static int run(int count, char **words)
{
    FILE *f = fopen(rule_seeds, "r");
    bool clean = count == 2 && !strcmp(words[1], "wgiven-sum");
    unsigned long long seed = 0;
    uint32_t seeds = 0;
    int fail = 0;
    int status;

    if (!f || count != 2) {
        memo_say("given-rules: give the name of a module\n");
        return (f && fclose(f), 2);
    }
    if (clean && memo_again(&status))
        return (fclose(f), status);
    memset(rule_reach, 0, sizeof(rule_reach));
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += check_seed(&rule_host, words[1], seed);
        seeds++;
    }
    fclose(f);
    fail += reached(rule_reach);
    memo_say("the given copies: %u seeds, %d fail\n", seeds, fail);
    status = fail ? 1 : 0;
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    int status;

    if (argc != 2)
        return (memo_say("usage: given-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_init(&rule_host, 0, argv);
    status = rows_run(run);
    host_free_modules();
    return (status);
}

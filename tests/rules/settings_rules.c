/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The rules of the backend settings, over wasm_read_settings.
** Usage: settings-rules <seed file>
** For each seed: make 1 valid settings set, 3 valid sets with each size at
** its edge (1 for each level, the flag on and off), and 1 set for each key
** with each fault kind. A valid set is accepted, and each value reaches its
** field. A set with 1 fault is refused with the exact text of that fault.
** Each fault kind, edge, level and flag value must be reached across the
** seeds, else the rule fails. A variant of the program with a check of the
** source cut out must fail by this claim.
*/
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut_main.h"
#include "wasm_inside.h"

static const char *const RULE_KEYS[WASM_SETTINGS] = {
    "reservation", "guard", "max_wasm_stack", "stack_margin", "watchdog_stack",
    "opt_level", "parallel_compilation"
};

static const enum backend_setting_kind RULE_KINDS[WASM_SETTINGS] = {
    BACKEND_INT, BACKEND_INT, BACKEND_INT, BACKEND_INT, BACKEND_INT,
    BACKEND_STRING, BACKEND_BOOL
};

static const char *const RULE_KIND_NAMES[] = {
    [BACKEND_BOOL] = "a flag", [BACKEND_INT] = "an integer",
    [BACKEND_FLOAT] = "a float", [BACKEND_STRING] = "a text"
};

static const char *const RULE_LEVELS[3] = { "none", "speed",
    "speed_and_size" };

enum rule_fault : uint8_t {
    RULE_UNKNOWN_KEY = 0,
    RULE_WRONG_KIND = 1,
    RULE_MISSING_KEY = 2,
    RULE_OUT_OF_RANGE = 3,
    RULE_UNKNOWN_LEVEL = 4
};
constexpr int RULE_FAULTS = 5;

enum rule_reach : uint8_t {
    REACH_EDGE = RULE_FAULTS,
    REACH_NONE,
    REACH_SPEED,
    REACH_SIZE,
    REACH_FLAG_OFF,
    REACH_FLAG_ON,
    REACH_COUNT
};

static const char *const RULE_REACH_NAMES[REACH_COUNT] = {
    "unknown-key", "wrong-kind", "missing-key", "out-of-range",
    "unknown-level", "edge", "none", "speed", "speed_and_size", "flag-off",
    "flag-on"
};

static uint32_t rule_reach[REACH_COUNT];

typedef struct {
    backend_setting_t s[WASM_SETTINGS];
    uint32_t count;
    char words[2][32];
    char want[256];
} rule_set_t;

static uint64_t rule_next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static int64_t rule_least(int k)
{
    return (k == WASM_KEY_STACK ? 1 : 0);
}

/* A size: often the edge, else any value from the edge to 2^62. */
static int64_t rule_size(uint64_t *x, int k, bool edge)
{
    if (edge || rule_next(x) % 4 == 0)
        return (rule_least(k));
    return (rule_least(k) + (int64_t)(rule_next(x) >> 2));
}

/*
** Each key once, in an order made from the seed. An edge set has each size
** at its edge, the level `edge - 1`, and the flag on for the level speed.
*/
static void rule_make_valid(rule_set_t *r, uint64_t *x, int edge)
{
    int order[WASM_SETTINGS];
    int k = 0;
    int j;
    int t;

    memset(r, 0, sizeof(*r));
    while (k < WASM_SETTINGS) {
        order[k] = k;
        k++;
    }
    k = WASM_SETTINGS - 1;
    while (k > 0) {
        j = (int)(rule_next(x) % (uint64_t)(k + 1));
        t = order[k];
        order[k] = order[j];
        order[j] = t;
        k--;
    }
    k = 0;
    while (k < WASM_SETTINGS) {
        j = order[k];
        r->s[k].key = RULE_KEYS[j];
        r->s[k].kind = RULE_KINDS[j];
        if (j == WASM_KEY_LEVEL)
            r->s[k].v.s = RULE_LEVELS[edge ? edge - 1 : rule_next(x) % 3];
        else if (j == WASM_KEY_COMPILE)
            r->s[k].v.b = edge ? edge == 2 : rule_next(x) & 1;
        else
            r->s[k].v.i = rule_size(x, j, edge != 0);
        k++;
    }
    r->count = WASM_SETTINGS;
}

static int rule_key_of(const backend_setting_t *s)
{
    int k = 0;

    while (k < WASM_SETTINGS && strcmp(RULE_KEYS[k], s->key))
        k++;
    return (k);
}

/* The slot of the key k in the set. */
static uint32_t rule_slot(const rule_set_t *r, int k)
{
    uint32_t n = 0;

    while (rule_key_of(&r->s[n]) != k)
        n++;
    return (n);
}

/*
** Put 1 fault of the kind f on the key k, and write its exact text.
** For a wrong kind, kind is the kind that the set states.
*/
static void rule_fault(rule_set_t *r, uint64_t *x, enum rule_fault f, int k,
    enum backend_setting_kind kind)
{
    uint32_t n = rule_slot(r, k);

    if (f == RULE_UNKNOWN_KEY) {
        snprintf(r->words[0], sizeof(r->words[0]), "key_%" PRIu64,
            rule_next(x) % 100000);
        r->s[n].key = r->words[0];
        snprintf(r->want, sizeof(r->want), "it knows no setting '%s'",
            r->words[0]);
    } else if (f == RULE_WRONG_KIND) {
        r->s[n].kind = kind;
        snprintf(r->want, sizeof(r->want), "%s must be %s", RULE_KEYS[k],
            RULE_KIND_NAMES[RULE_KINDS[k]]);
    } else if (f == RULE_MISSING_KEY) {
        r->s[n] = r->s[WASM_SETTINGS - 1];
        r->count = WASM_SETTINGS - 1;
        snprintf(r->want, sizeof(r->want), "%s is unset", RULE_KEYS[k]);
    } else if (f == RULE_OUT_OF_RANGE) {
        r->s[n].v.i = rule_next(x) % 4 == 0 ? rule_least(k) - 1
            : rule_least(k) - 1 - (int64_t)(rule_next(x) >> 2);
        snprintf(r->want, sizeof(r->want), "%s is %lld bytes, and it must be "
            "%lld or more", RULE_KEYS[k], (long long)r->s[n].v.i,
            (long long)rule_least(k));
    } else {
        snprintf(r->words[1], sizeof(r->words[1]), "%s%c",
            RULE_LEVELS[rule_next(x) % 3], (char)('a' + rule_next(x) % 26));
        r->s[n].v.s = r->words[1];
        snprintf(r->want, sizeof(r->want), "opt_level is '%s', and it can be "
            "none, speed or speed_and_size", r->words[1]);
    }
}

/* Whether the fault f applies to the key k, with the kind for a wrong kind. */
static bool rule_applies(enum rule_fault f, int k,
    enum backend_setting_kind kind)
{
    if (f == RULE_WRONG_KIND)
        return (kind != RULE_KINDS[k]);
    if (f == RULE_OUT_OF_RANGE)
        return (k < 5);
    if (f == RULE_UNKNOWN_LEVEL)
        return (k == WASM_KEY_LEVEL);
    return (kind == BACKEND_BOOL);
}

static uint64_t rule_field(const wasm_settings_t *w, int k)
{
    const uint64_t f[5] = { w->reservation, w->guard, w->wasm_stack,
        w->stack_margin, w->watchdog_stack };

    return (f[k]);
}

/* Counts the edges, levels and flag values that a valid set reaches. */
static void rule_count_valid(const rule_set_t *r)
{
    uint32_t n = 0;
    int k;

    while (n < r->count) {
        k = rule_key_of(&r->s[n]);
        if (k < 5 && r->s[n].v.i == rule_least(k))
            rule_reach[REACH_EDGE]++;
        if (k == WASM_KEY_COMPILE)
            rule_reach[r->s[n].v.b ? REACH_FLAG_ON : REACH_FLAG_OFF]++;
        for (int l = 0; k == WASM_KEY_LEVEL && l < 3; l++)
            rule_reach[REACH_NONE + l] += !strcmp(RULE_LEVELS[l], r->s[n].v.s);
        n++;
    }
}

/* The valid set: accepted, and each value in its field. */
static int rule_check_valid(uint64_t seed, const rule_set_t *r)
{
    wasm_settings_t w;
    backend_err_t err = {};
    uint32_t n = 0;
    int k;

    memset(&w, 0xab, sizeof(w));
    rule_count_valid(r);
    if (wasm_read_settings(&w, r->s, r->count, &err)) {
        printf("seed %" PRIu64 ": a valid set refused: %s\n", seed, err.text);
        return (1);
    }
    while (n < r->count) {
        k = rule_key_of(&r->s[n]);
        if ((k < 5 && rule_field(&w, k) != (uint64_t)r->s[n].v.i)
            || (k == WASM_KEY_LEVEL
                && strcmp(RULE_LEVELS[w.opt_level], r->s[n].v.s))
            || (k == WASM_KEY_COMPILE
                && w.parallel_compilation != r->s[n].v.b)) {
            printf("seed %" PRIu64 ": %s did not reach its field\n", seed,
                RULE_KEYS[k]);
            return (1);
        }
        n++;
    }
    return (0);
}

/* A set with 1 fault: refused with the exact text. The rule prints the first
** right text of each fault, so the check of the messages finds it. */
static int rule_check_fault(uint64_t seed, const rule_set_t *r, int f)
{
    static bool said[RULE_FAULTS];
    wasm_settings_t w = {};
    backend_err_t err = {};

    if (!wasm_read_settings(&w, r->s, r->count, &err)) {
        printf("seed %" PRIu64 ": accepted, and it must give '%s'\n", seed,
            r->want);
        return (1);
    }
    if (strcmp(err.text, r->want)) {
        printf("seed %" PRIu64 ": gave '%s', and it must give '%s'\n", seed,
            err.text, r->want);
        return (1);
    }
    if (!said[f])
        printf("a refused set: %s\n", err.text);
    said[f] = true;
    return (0);
}

/*
** Each key with each fault kind, and each wrong kind of each key, on each
** seed. The seed chooses the values and the order of the keys only.
*/
static int rule_seed(uint64_t seed)
{
    uint64_t x = seed * 0x9e3779b97f4a7c15ull + 0x2545f4914f6cdd1dull;
    rule_set_t r;
    int f = 0;
    int k;
    int kind;
    int bad;

    if (!x)
        x = 1;
    rule_make_valid(&r, &x, 0);
    bad = rule_check_valid(seed, &r);
    for (int edge = 1; edge <= 3 && !bad; edge++) {
        rule_make_valid(&r, &x, edge);
        bad = rule_check_valid(seed, &r);
    }
    while (f < RULE_FAULTS && !bad) {
        k = 0;
        while (k < WASM_SETTINGS && !bad) {
            kind = BACKEND_BOOL;
            while (kind <= BACKEND_STRING && !bad) {
                if (rule_applies((enum rule_fault)f, k,
                        (enum backend_setting_kind)kind)) {
                    rule_make_valid(&r, &x, 0);
                    rule_fault(&r, &x, (enum rule_fault)f, k,
                        (enum backend_setting_kind)kind);
                    rule_reach[f]++;
                    bad = rule_check_fault(seed, &r, f);
                }
                kind++;
            }
            k++;
        }
        f++;
    }
    return (bad);
}

static int rule_reached(void)
{
    int missed = 0;

    printf("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        printf(" %s %u", RULE_REACH_NAMES[r], rule_reach[r]);
    printf("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!rule_reach[r]) {
            printf("the seeds did not reach %s\n", RULE_REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_main(int argc, char **argv)
{
    unsigned long long seed;
    FILE *file = argc == 2 ? fopen(argv[1], "r") : nullptr;
    int seeds = 0;
    int fails = 0;

    if (!file) {
        printf("usage: settings-rules <seeds>\n");
        return (2);
    }
    while (fscanf(file, "%llu", &seed) == 1) {
        fails += rule_seed(seed);
        seeds++;
    }
    fclose(file);
    fails += rule_reached();
    printf("the backend settings: %d seeds, %d fail\n", seeds, fails);
    return (fails != 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

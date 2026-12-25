/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: module_list_imports gives the count of the imports of each module,
** and writes the first max of them, each with its namespace, its field and
** its kind: a function as BACKEND_IMPORT_FUNC, a memory as
** BACKEND_IMPORT_MEMORY, and a table or a global as BACKEND_IMPORT_OTHER. It
** writes no entry past max.
** Usage: wasm-import-rules <backend> <seeds> [<cut>]
** Each seed makes IMPORT_MODULES modules of seeded imports, and lists each one
** with a seeded max. The first 3 modules of each seed are forced: 1 import of
** each kind with max at the count, a max below the count with an empty name
** and a name with a zero byte, and a module with no import. Each kind and
** each edge must be reached across the seeds, else the rule fails.
** The backend is an argument, so a false case gives the path of the cut build,
** and the name of its cut last: tests/rules/cut_backend.h.
*/
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_backend.h"
#include "cut_backend.h"

constexpr uint32_t IMPORT_MODULES = 12;
constexpr uint32_t IMPORT_MAX = 12;
constexpr uint32_t IMPORT_ROOM = IMPORT_MAX + 2;
constexpr uint32_t IMPORT_NAME = 12;
constexpr uint8_t IMPORT_CANARY = 0xA5;

static const backend_setting_t IMPORT_SETTINGS[] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 64ll << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } }
};

/* The kinds of an import of the binary format, in its order. */
enum import_kind_of : uint8_t {
    KIND_FUNC = 0,
    KIND_TABLE,
    KIND_MEMORY,
    KIND_GLOBAL,
    KIND_COUNT
};

static const enum backend_import_kind IMPORT_KINDS[KIND_COUNT] = {
    BACKEND_IMPORT_FUNC, BACKEND_IMPORT_OTHER, BACKEND_IMPORT_MEMORY,
    BACKEND_IMPORT_OTHER
};

enum import_reach : uint8_t {
    REACH_FUNC = 0,
    REACH_TABLE,
    REACH_MEMORY,
    REACH_GLOBAL,
    REACH_SHORT,
    REACH_AT,
    REACH_ROOM,
    REACH_NONE,
    REACH_EMPTY,
    REACH_ZERO,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "func", "table", "memory", "global", "max-below-count", "max-at-count",
    "max-past-count", "no-import", "empty-name", "zero-byte"
};

typedef struct {
    uint8_t kind;
    uint8_t ns_len;
    uint8_t field_len;
    char ns[IMPORT_NAME];
    char field[IMPORT_NAME];
} item_t;

typedef struct {
    uint8_t bytes[2048];
    size_t len;
} buf_t;

typedef struct {
    item_t items[IMPORT_MAX];
    uint32_t count;
    uint32_t max;
} plan_t;

typedef struct {
    backend_api_t api;
    backend_t *be;
    uint64_t x;
    uint64_t seed;
    uint32_t reach[REACH_COUNT];
} rule_t;

static uint64_t next(rule_t *r)
{
    r->x ^= r->x << 13;
    r->x ^= r->x >> 7;
    r->x ^= r->x << 17;
    return (r->x);
}

static uint32_t pick(rule_t *r, uint32_t n)
{
    return ((uint32_t)(next(r) % n));
}

static void put_byte(buf_t *b, uint8_t v)
{
    b->bytes[b->len++] = v;
}

static void put_leb(buf_t *b, uint32_t v)
{
    do {
        uint8_t low = (uint8_t)(v & 0x7F);

        v >>= 7;
        put_byte(b, (uint8_t)(low | (v ? 0x80 : 0)));
    } while (v);
}

static void put_name(buf_t *b, const char *name, uint8_t len)
{
    put_leb(b, len);
    memcpy(b->bytes + b->len, name, len);
    b->len += len;
}

/* The descriptor of a function of type 0, a table, a memory or a global. */
static void put_kind(buf_t *b, uint8_t kind)
{
    static const uint8_t desc[KIND_COUNT][4] = {
        { 0x00, 0x00 }, { 0x01, 0x70, 0x00, 0x00 }, { 0x02, 0x00, 0x00 },
        { 0x03, 0x7F, 0x00 }
    };
    static const uint8_t size[KIND_COUNT] = { 2, 4, 3, 3 };

    memcpy(b->bytes + b->len, desc[kind], size[kind]);
    b->len += size[kind];
}

/* A module with 1 type, () -> (), and the imports of the plan. */
static void build(const plan_t *p, buf_t *out)
{
    static const uint8_t head[] = {
        0x00, 'a', 's', 'm', 0x01, 0x00, 0x00, 0x00,
        0x01, 0x04, 0x01, 0x60, 0x00, 0x00
    };
    buf_t body = { };

    put_leb(&body, p->count);
    for (uint32_t i = 0; i < p->count; i++) {
        put_name(&body, p->items[i].ns, p->items[i].ns_len);
        put_name(&body, p->items[i].field, p->items[i].field_len);
        put_kind(&body, p->items[i].kind);
    }
    out->len = 0;
    memcpy(out->bytes, head, sizeof(head));
    out->len = sizeof(head);
    put_byte(out, 0x02);
    put_leb(out, (uint32_t)body.len);
    memcpy(out->bytes + out->len, body.bytes, body.len);
    out->len += body.len;
}

/* Seeded letters. 1 name in 8 is empty, and 1 in 8 has a zero byte. */
static void make_name(rule_t *r, char *name, uint8_t *len)
{
    uint32_t form = pick(r, 8);

    *len = form == 0 ? 0 : (uint8_t)(1 + pick(r, IMPORT_NAME));
    for (uint8_t i = 0; i < *len; i++)
        name[i] = (char)('a' + pick(r, 26));
    if (form == 1 && *len > 1)
        name[pick(r, *len)] = 0;
}

static void make_plan(rule_t *r, plan_t *p, uint32_t n)
{
    p->count = n == 0 ? 0 : n == 1 ? KIND_COUNT : n == 2 ? 2 + pick(r, 5)
        : pick(r, IMPORT_MAX + 1);
    for (uint32_t i = 0; i < p->count; i++) {
        item_t *it = &p->items[i];

        it->kind = (uint8_t)(n == 1 ? (i + r->seed) % KIND_COUNT
            : pick(r, KIND_COUNT));
        make_name(r, it->ns, &it->ns_len);
        make_name(r, it->field, &it->field_len);
    }
    if (n == 2) {
        p->items[0].ns_len = 0;
        p->items[1].field_len = 3;
        memcpy(p->items[1].field, "a\0b", 3);
    }
    p->max = n == 1 ? p->count : n == 2 ? p->count - 1 - pick(r, 2)
        : pick(r, p->count + 3);
}

static int say(rule_t *r, const char *what, uint32_t i, const plan_t *p)
{
    printf("seed %" PRIu64 ": a module of %u imports, max %u: entry %u %s\n",
        r->seed, p->count, p->max, i, what);
    return (1);
}

static void count_reach(rule_t *r, const plan_t *p)
{
    uint32_t listed = p->max < p->count ? p->max : p->count;

    r->reach[p->max < p->count ? REACH_SHORT : p->max == p->count ? REACH_AT
        : REACH_ROOM]++;
    r->reach[REACH_NONE] += p->count == 0;
    for (uint32_t i = 0; i < listed; i++) {
        const item_t *it = &p->items[i];

        r->reach[REACH_FUNC + it->kind]++;
        r->reach[REACH_EMPTY] += !it->ns_len || !it->field_len;
        r->reach[REACH_ZERO] += memchr(it->ns, 0, it->ns_len) != nullptr
            || memchr(it->field, 0, it->field_len) != nullptr;
    }
}

static int check_entry(rule_t *r, const plan_t *p, const backend_import_t *o,
    uint32_t i)
{
    const item_t *it = &p->items[i];

    if (o->ns_len != it->ns_len || (it->ns_len
            && memcmp(o->ns, it->ns, it->ns_len)))
        return (say(r, "has another namespace", i, p));
    if (o->field_len != it->field_len || (it->field_len
            && memcmp(o->field, it->field, it->field_len)))
        return (say(r, "has another field", i, p));
    if (o->kind != IMPORT_KINDS[it->kind])
        return (say(r, "has another kind", i, p));
    return (0);
}

static int check_plan(rule_t *r, const plan_t *p)
{
    backend_err_t err = { };
    backend_import_t out[IMPORT_ROOM];
    backend_source_t source = { };
    backend_module_t *m;
    buf_t bin;
    uint32_t got;
    uint32_t listed = p->max < p->count ? p->max : p->count;
    uint8_t canary[sizeof(backend_import_t)];
    int failed = 0;

    build(p, &bin);
    source.bytes = bin.bytes;
    source.len = bin.len;
    m = r->api.module_compile(r->be, &source, &err);
    if (!m)
        return (printf("seed %" PRIu64 ": a module of %u imports: %s\n",
            r->seed, p->count, err.text), 1);
    memset(out, IMPORT_CANARY, sizeof(out));
    memset(canary, IMPORT_CANARY, sizeof(canary));
    got = r->api.module_list_imports(m, out, p->max);
    if (got != p->count)
        failed = (printf("seed %" PRIu64 ": a module of %u imports with max "
            "%u: the list gives %u\n", r->seed, p->count, p->max, got), 1);
    for (uint32_t i = 0; i < listed && !failed; i++)
        failed = check_entry(r, p, &out[i], i);
    for (uint32_t i = listed; i < IMPORT_ROOM && !failed; i++)
        if (memcmp(&out[i], canary, sizeof(canary)))
            failed = say(r, "is written past max", i, p);
    r->api.module_destroy(m);
    if (!failed)
        count_reach(r, p);
    return (failed);
}

static int run_seeds(rule_t *r, FILE *seeds)
{
    unsigned long long seed;
    plan_t p;
    int count = 0;
    int failed = 0;
    int missed = 0;

    while (fscanf(seeds, "%llu", &seed) == 1) {
        r->seed = seed;
        r->x = seed * 2'685'821'657'736'338'717ull + 1;
        count++;
        for (uint32_t n = 0; n < IMPORT_MODULES; n++) {
            make_plan(r, &p, n);
            if (check_plan(r, &p)) {
                failed++;
                break;
            }
        }
    }
    printf("reach of the lists:");
    for (int k = 0; k < REACH_COUNT; k++)
        printf(" %s %u", REACH_NAMES[k], r->reach[k]);
    printf("\n");
    for (int k = 0; k < REACH_COUNT; k++) {
        if (!r->reach[k]) {
            printf("the seeds did not reach %s\n", REACH_NAMES[k]);
            missed = 1;
        }
    }
    printf("the imports listed: %d seeds, %d fail\n", count, failed + missed);
    return (failed || missed || !count);
}

int main(int argc, char **argv)
{
    constexpr uint32_t count = sizeof(IMPORT_SETTINGS)
        / sizeof(*IMPORT_SETTINGS);
    backend_setting_t settings[count + 1];
    rule_t r = { };
    backend_err_t err = { };
    bool known = argc == 3 || argc == 4;
    FILE *seeds = known ? fopen(argv[2], "r") : nullptr;
    void *lib = seeds ? backend_open(argv[1], &r.api, &err) : nullptr;
    int failed = 1;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (!known)
        printf("usage: wasm-import-rules <backend> <seeds> [<cut>]\n");
    else if (!seeds)
        printf("cannot read the seeds %s\n", argv[2]);
    else if (!lib)
        printf("backend %s: %s\n", argv[1], err.text);
    else if (!(r.be = r.api.backend_create(settings, cut_settings(
            IMPORT_SETTINGS, count, argc == 4 ? argv[3] : nullptr, settings),
            &err)))
        printf("backend_create: %s\n", err.text);
    else
        failed = run_seeds(&r, seeds);
    if (r.be)
        r.api.backend_destroy(r.be);
    if (lib)
        backend_close(lib);
    if (seeds)
        fclose(seeds);
    return (failed);
}

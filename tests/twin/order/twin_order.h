/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The order rule, the same on both backends. For each seed: a generated header
** and TWIN_ORDER_CALLS generated calls of the accessors, the column copies and
** the toggle calls. Each call fails a random set of its checks, and the backend
** must fail the first of them in the order slot, access, write, field, kind,
** table, column, row: the order of bridge_native_check_cell of BB-Native, and
** of the accessors of BB-Wasm. The values past the types pass or fail at
** random, so a check that comes too early fails the rule.
*/
#ifndef TWIN_ORDER_H
    #define TWIN_ORDER_H

    #include <stddef.h>
    #include <stdint.h>
    #include <stdio.h>
    #include <string.h>

    #include "bridge_abi.h"
    #include "bridge_check.h"

constexpr uint32_t TWIN_ORDER_PRIVATE = 1'024;
constexpr uint32_t TWIN_ORDER_SHARED = 8'192;
constexpr uint32_t TWIN_ORDER_CALLS = 1'024;
constexpr uint32_t TWIN_ORDER_TYPES = 8;
constexpr uint32_t TWIN_ORDER_TABLES = 4;
constexpr uint32_t TWIN_ORDER_SLOTS = TWIN_ORDER_TYPES + 2;
constexpr uint32_t TWIN_ORDER_ACCESS = 256;
constexpr uint32_t TWIN_ORDER_STRIDES = 320;
constexpr uint32_t TWIN_ORDER_WRITES = 384;
constexpr uint32_t TWIN_ORDER_KINDS = 448;
constexpr uint32_t TWIN_ORDER_KEPT = 512;
constexpr uint32_t TWIN_ORDER_COLUMNS = 576;
constexpr uint32_t TWIN_ORDER_DATA = 256;

/* The kinds of call. */
enum twin_order_call : uint8_t {
    TWIN_ORDER_GET,
    TWIN_ORDER_SET,
    TWIN_ORDER_COLUMN_GET,
    TWIN_ORDER_COLUMN_SET,
    TWIN_ORDER_IS_ON,
    TWIN_ORDER_SET_TOGGLE,
    TWIN_ORDER_NEXT_ON,
    TWIN_ORDER_KINDS_OF_CALL
};

/* The checks, in the order that both backends must keep. */
enum twin_order_step : uint8_t {
    TWIN_ORDER_SLOT,
    TWIN_ORDER_GRANT,
    TWIN_ORDER_WRITE,
    TWIN_ORDER_FIELD,
    TWIN_ORDER_KIND,
    TWIN_ORDER_TABLE,
    TWIN_ORDER_COLUMN,
    TWIN_ORDER_ROW,
    TWIN_ORDER_KEPT_CELL,
    TWIN_ORDER_RUNS,
    TWIN_ORDER_STEPS
};

static const char *const TWIN_ORDER_CALL_NAMES[TWIN_ORDER_KINDS_OF_CALL] = {
    "get", "set", "column get", "column set", "is_on", "set_toggle", "next_on"
};

static const char *const TWIN_ORDER_STEP_NAMES[TWIN_ORDER_STEPS] = {
    "slot", "access", "write", "field", "kind", "table", "column", "row",
    "kept", "runs"
};

    #define TWIN_ORDER_BIT(step) (1u << (step))
    #define TWIN_ORDER_FIRSTS_GET (TWIN_ORDER_BIT(TWIN_ORDER_SLOT) \
        | TWIN_ORDER_BIT(TWIN_ORDER_GRANT) | TWIN_ORDER_BIT(TWIN_ORDER_FIELD) \
        | TWIN_ORDER_BIT(TWIN_ORDER_TABLE) | TWIN_ORDER_BIT(TWIN_ORDER_COLUMN) \
        | TWIN_ORDER_BIT(TWIN_ORDER_ROW) | TWIN_ORDER_BIT(TWIN_ORDER_KEPT_CELL) \
        | TWIN_ORDER_BIT(TWIN_ORDER_RUNS))
    #define TWIN_ORDER_FIRSTS_COLUMN (TWIN_ORDER_BIT(TWIN_ORDER_SLOT) \
        | TWIN_ORDER_BIT(TWIN_ORDER_GRANT) | TWIN_ORDER_BIT(TWIN_ORDER_FIELD) \
        | TWIN_ORDER_BIT(TWIN_ORDER_KIND) | TWIN_ORDER_BIT(TWIN_ORDER_TABLE) \
        | TWIN_ORDER_BIT(TWIN_ORDER_COLUMN) | TWIN_ORDER_BIT(TWIN_ORDER_ROW) \
        | TWIN_ORDER_BIT(TWIN_ORDER_RUNS))
    #define TWIN_ORDER_FIRSTS_TOGGLE (TWIN_ORDER_BIT(TWIN_ORDER_SLOT) \
        | TWIN_ORDER_BIT(TWIN_ORDER_GRANT) | TWIN_ORDER_BIT(TWIN_ORDER_KIND) \
        | TWIN_ORDER_BIT(TWIN_ORDER_TABLE) | TWIN_ORDER_BIT(TWIN_ORDER_COLUMN) \
        | TWIN_ORDER_BIT(TWIN_ORDER_ROW) | TWIN_ORDER_BIT(TWIN_ORDER_RUNS))
    #define TWIN_ORDER_SETS (TWIN_ORDER_BIT(TWIN_ORDER_WRITE))
    #define TWIN_ORDER_LAST (TWIN_ORDER_BIT(TWIN_ORDER_TABLE) \
        | TWIN_ORDER_BIT(TWIN_ORDER_ROW) | TWIN_ORDER_BIT(TWIN_ORDER_KEPT_CELL) \
        | TWIN_ORDER_BIT(TWIN_ORDER_RUNS))

/*
** The checks that the seeds must reach as the first that fails, for each kind
** of call. A check that a later check can follow must also be reached with a
** later check of another code that fails too: only then does the order show.
*/
static const uint32_t TWIN_ORDER_FIRSTS[TWIN_ORDER_KINDS_OF_CALL] = {
    TWIN_ORDER_FIRSTS_GET, TWIN_ORDER_FIRSTS_GET | TWIN_ORDER_SETS,
    TWIN_ORDER_FIRSTS_COLUMN, TWIN_ORDER_FIRSTS_COLUMN | TWIN_ORDER_SETS,
    TWIN_ORDER_FIRSTS_TOGGLE, TWIN_ORDER_FIRSTS_TOGGLE | TWIN_ORDER_SETS,
    TWIN_ORDER_FIRSTS_TOGGLE & ~TWIN_ORDER_BIT(TWIN_ORDER_ROW)
};

/* The memories of a module: the private memory of the header, and the shared memory. */
typedef struct {
    uint8_t *priv;
    uint8_t *shared;
    uint64_t state;
} twin_order_world_t;

/* One generated call. A toggle call has no field and no width. */
typedef struct {
    enum twin_order_call call;
    uint32_t slot;
    uint32_t table;
    uint32_t row;
    uint32_t first;
    uint32_t count;
    uint32_t field;
    uint32_t width;
} twin_order_call_t;

/* The checks that each call reached first, and with a later check of another code that fails too. */
typedef struct {
    uint32_t first[TWIN_ORDER_KINDS_OF_CALL][TWIN_ORDER_STEPS];
    uint32_t masked[TWIN_ORDER_KINDS_OF_CALL][TWIN_ORDER_STEPS];
    uint32_t calls;
} twin_order_tally_t;

/* Gives a number below n, from splitmix64. */
static inline uint32_t twin_order_pick(twin_order_world_t *w, uint32_t n)
{
    uint64_t z = (w->state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)(((z ^ (z >> 31)) >> 32) % n));
}

static inline void twin_order_put(uint8_t *at, uint32_t byte, uint32_t v)
{
    memcpy(at + byte, &v, sizeof(v));
}

static inline uint32_t twin_order_get(const uint8_t *at, uint32_t byte)
{
    uint32_t v;

    memcpy(&v, at + byte, sizeof(v));
    return (v);
}

/* Gives the field of the header at its offset. */
static inline uint32_t twin_order_header(const twin_order_world_t *w,
    size_t offset)
{
    return (twin_order_get(w->priv, (uint32_t)offset));
}

/*
** Lays out a column of rows of the stride from at: 16 bytes before it hold
** the address of its bits and the count of the rows on. Gives the column.
*/
static inline uint32_t twin_order_column(twin_order_world_t *w, uint32_t *at,
    uint32_t rows, uint32_t stride)
{
    uint32_t base = *at + 16u;
    uint32_t bits = (base + rows * stride + 7u) & ~7u;

    twin_order_put(w->shared, base - 16u, bits);
    twin_order_put(w->shared, base - 12u, 0);
    *at = bits + 8u;
    return (base);
}

/*
** Writes the values of one slot. Each fails in 1 draw of 3, but the access:
** it lets a read in 3 draws of 4 and a write in 1 of 2, so 8 seeds reach the
** sets of a toggle that pass their grants.
*/
static inline void twin_order_slot(twin_order_world_t *w, uint32_t k,
    uint32_t *at)
{
    static const uint32_t strides[] = { 4, 8, 12, 16, 24 };
    static const uint32_t kinds[] = { BRIDGE_TABLE, BRIDGE_TOGGLE,
        BRIDGE_SINGLETON };
    static const uint8_t levels[] = { 0, BRIDGE_READ, BRIDGE_WRITE,
        BRIDGE_WRITE };

    w->priv[TWIN_ORDER_ACCESS + k] = levels[twin_order_pick(w, 4)];
    twin_order_put(w->priv, TWIN_ORDER_STRIDES + 4u * k,
        strides[twin_order_pick(w, 5)]);
    twin_order_put(w->priv, TWIN_ORDER_WRITES + 4u * k,
        twin_order_pick(w, 3) != 0);
    twin_order_put(w->priv, TWIN_ORDER_KINDS + 4u * k,
        kinds[twin_order_pick(w, 3)]);
    if (twin_order_pick(w, 3) != 0) {
        twin_order_put(w->priv, TWIN_ORDER_KEPT + 4u * k, *at);
        *at += 24u;
    }
}

/* Writes the header of a seed, its lists, and the columns in the shared memory. */
static inline void twin_order_make_world(twin_order_world_t *w, uint64_t seed)
{
    uint32_t at = TWIN_ORDER_DATA;
    uint32_t types;
    uint32_t tables;

    w->state = seed * 0x2545'F491'4F6C'DD1Du;
    memset(w->priv, 0, TWIN_ORDER_PRIVATE);
    memset(w->shared, 0, TWIN_ORDER_SHARED);
    types = 1 + twin_order_pick(w, TWIN_ORDER_TYPES);
    tables = 1 + twin_order_pick(w, TWIN_ORDER_TABLES);
    twin_order_put(w->priv, offsetof(bridge_header_t, types), types);
    twin_order_put(w->priv, offsetof(bridge_header_t, tables), tables);
    twin_order_put(w->priv, offsetof(bridge_header_t, column_base),
        TWIN_ORDER_COLUMNS);
    twin_order_put(w->priv, offsetof(bridge_header_t, stride),
        TWIN_ORDER_STRIDES);
    twin_order_put(w->priv, offsetof(bridge_header_t, write),
        TWIN_ORDER_WRITES);
    twin_order_put(w->priv, offsetof(bridge_header_t, kind), TWIN_ORDER_KINDS);
    twin_order_put(w->priv, offsetof(bridge_header_t, kept), TWIN_ORDER_KEPT);
    twin_order_put(w->priv, offsetof(bridge_header_t, access),
        twin_order_pick(w, 8) != 0 ? TWIN_ORDER_ACCESS : 0);
    for (uint32_t t = 0; t < tables; t++)
        twin_order_put(w->shared, 4u * t, twin_order_pick(w, 7));
    for (uint32_t k = 0; k < TWIN_ORDER_SLOTS; k++)
        twin_order_slot(w, k, &at);
    for (uint32_t t = 0; t < tables; t++)
        for (uint32_t k = 0; k < types; k++)
            if (twin_order_pick(w, 3) != 0)
                twin_order_put(w->priv, TWIN_ORDER_COLUMNS + 4u * (t * types
                    + k), twin_order_column(w, &at, twin_order_get(w->shared,
                    4u * t), twin_order_get(w->priv, TWIN_ORDER_STRIDES
                    + 4u * k)));
}

/* Gives a call of a random kind, with values that pass or fail each check. */
static inline twin_order_call_t twin_order_make_call(twin_order_world_t *w)
{
    twin_order_call_t c = { };
    uint32_t types = twin_order_header(w, offsetof(bridge_header_t, types));
    uint32_t tables = twin_order_header(w, offsetof(bridge_header_t, tables));
    uint32_t stride;
    uint32_t rows;

    c.call = (enum twin_order_call)twin_order_pick(w, TWIN_ORDER_KINDS_OF_CALL);
    c.slot = twin_order_pick(w, types + 2);
    c.table = twin_order_pick(w, tables + 1);
    stride = twin_order_get(w->priv, TWIN_ORDER_STRIDES + 4u * c.slot);
    rows = c.table < tables ? twin_order_get(w->shared, 4u * c.table) : 6;
    c.row = twin_order_pick(w, rows + 2);
    c.first = twin_order_pick(w, rows + 2);
    c.count = twin_order_pick(w, rows + 2);
    if (c.call <= TWIN_ORDER_SET)
        c.width = 1u << twin_order_pick(w, 4);
    else if (c.call <= TWIN_ORDER_COLUMN_SET)
        c.width = 1 + twin_order_pick(w, stride + 1);
    if (c.call <= TWIN_ORDER_COLUMN_SET)
        c.field = twin_order_pick(w, stride + 2);
    return (c);
}

/* Gives the checks of the table, its column and its rows that fail. */
static inline uint32_t twin_order_fails_late(const twin_order_world_t *w,
    const twin_order_call_t *c)
{
    uint32_t types = twin_order_header(w, offsetof(bridge_header_t, types));
    uint32_t tables = twin_order_header(w, offsetof(bridge_header_t, tables));
    uint32_t fails = 0;
    uint32_t rows;

    if (c->table >= tables)
        return (TWIN_ORDER_BIT(TWIN_ORDER_TABLE));
    if (c->slot < types && !twin_order_get(w->priv, TWIN_ORDER_COLUMNS
            + 4u * (c->table * types + c->slot)))
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_COLUMN);
    rows = twin_order_get(w->shared, 4u * c->table);
    if (c->call == TWIN_ORDER_COLUMN_GET || c->call == TWIN_ORDER_COLUMN_SET)
        return (fails | (c->first + (uint64_t)c->count > rows
            ? TWIN_ORDER_BIT(TWIN_ORDER_ROW) : 0));
    if (c->call != TWIN_ORDER_NEXT_ON && c->row >= rows)
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_ROW);
    return (fails);
}

/* Gives the checks of the kind of the slot that fail. */
static inline uint32_t twin_order_fails_kind(const twin_order_world_t *w,
    const twin_order_call_t *c)
{
    uint32_t kind = twin_order_get(w->priv, TWIN_ORDER_KINDS + 4u * c->slot);
    bool rows = kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE;

    if (c->call <= TWIN_ORDER_SET && !rows)
        return (twin_order_get(w->priv, TWIN_ORDER_KEPT + 4u * c->slot) ? 0
            : TWIN_ORDER_BIT(TWIN_ORDER_KEPT_CELL));
    if (c->call <= TWIN_ORDER_SET)
        return (twin_order_fails_late(w, c));
    if (c->call <= TWIN_ORDER_COLUMN_SET && !rows)
        return (TWIN_ORDER_BIT(TWIN_ORDER_KIND) | twin_order_fails_late(w, c));
    if (c->call > TWIN_ORDER_COLUMN_SET && kind != BRIDGE_TOGGLE)
        return (TWIN_ORDER_BIT(TWIN_ORDER_KIND) | twin_order_fails_late(w, c));
    return (twin_order_fails_late(w, c));
}

/* Gives each check of the call that fails, a bit of its step each. */
static inline uint32_t twin_order_fails(const twin_order_world_t *w,
    const twin_order_call_t *c)
{
    bool set = c->call == TWIN_ORDER_SET || c->call == TWIN_ORDER_COLUMN_SET
        || c->call == TWIN_ORDER_SET_TOGGLE;
    uint32_t access = twin_order_header(w, offsetof(bridge_header_t, access));
    uint32_t stride = twin_order_get(w->priv, TWIN_ORDER_STRIDES
        + 4u * c->slot);
    uint32_t fails = twin_order_fails_kind(w, c);

    if (c->slot >= twin_order_header(w, offsetof(bridge_header_t, types)))
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_SLOT);
    if (access && w->priv[access + c->slot] < (set ? BRIDGE_WRITE
            : BRIDGE_READ))
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_GRANT);
    if (set && !twin_order_get(w->priv, TWIN_ORDER_WRITES + 4u * c->slot))
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_WRITE);
    if (c->field + (uint64_t)c->width > stride)
        fails |= TWIN_ORDER_BIT(TWIN_ORDER_FIELD);
    return (fails);
}

/* Gives the code of include/bridge_check.h that a step fails with, for the call. */
static inline uint32_t twin_order_code(const twin_order_call_t *c,
    enum twin_order_step step)
{
    static const uint32_t codes[TWIN_ORDER_STEPS] = {
        BRIDGE_CHECK_SLOT, BRIDGE_CHECK_ACCESS, BRIDGE_CHECK_WRITE,
        BRIDGE_CHECK_FIELD, BRIDGE_CHECK_COLUMN, BRIDGE_CHECK_TABLE,
        BRIDGE_CHECK_COLUMN, BRIDGE_CHECK_ROW, BRIDGE_CHECK_KEPT, 0
    };

    if (step == TWIN_ORDER_KIND && c->call > TWIN_ORDER_COLUMN_SET)
        return (BRIDGE_CHECK_TOGGLE);
    return (codes[step]);
}

/* Gives the first step that fails, or TWIN_ORDER_RUNS. */
static inline enum twin_order_step twin_order_first(uint32_t fails)
{
    uint32_t step = 0;

    while (step < TWIN_ORDER_RUNS && !(fails & TWIN_ORDER_BIT(step)))
        step++;
    return ((enum twin_order_step)step);
}

/*
** Whether a later step that fails has another code than the first: only then
** does the call show the order. The kind and the column of a column call
** both give BRIDGE_CHECK_COLUMN.
*/
static inline bool twin_order_shows(const twin_order_call_t *c,
    uint32_t fails, enum twin_order_step first)
{
    for (uint32_t s = first + 1u; s < TWIN_ORDER_RUNS; s++)
        if ((fails & TWIN_ORDER_BIT(s)) && twin_order_code(c,
                (enum twin_order_step)s) != twin_order_code(c, first))
            return (true);
    return (false);
}

/*
** Runs the calls of a seed through the backend: run gives 0 when a call
** passes, or the code of the check it failed. Gives 1 at the first call whose
** code is not the code of the first step that fails, and prints it.
*/
static inline int twin_order_seed(twin_order_world_t *w, uint64_t seed,
    uint32_t (*run)(void *ctx, const twin_order_call_t *c), void *ctx,
    twin_order_tally_t *t)
{
    twin_order_make_world(w, seed);
    for (uint32_t i = 0; i < TWIN_ORDER_CALLS; i++) {
        twin_order_call_t c = twin_order_make_call(w);
        uint32_t fails = twin_order_fails(w, &c);
        enum twin_order_step step = twin_order_first(fails);
        uint32_t want = twin_order_code(&c, step);
        uint32_t got = run(ctx, &c);

        t->calls++;
        t->first[c.call][step]++;
        t->masked[c.call][step] += twin_order_shows(&c, fails, step);
        if (got != want)
            return (printf("seed %llu: call %u: %s slot %u table %u row %u "
                "first %u count %u field %u width %u: the first check that "
                "fails is %s, code %u, and the backend failed the code %u\n",
                (unsigned long long)seed, i, TWIN_ORDER_CALL_NAMES[c.call],
                c.slot, c.table, c.row, c.first, c.count, c.field, c.width,
                TWIN_ORDER_STEP_NAMES[step], want, got), 1);
    }
    return (0);
}

/* Gives the count of the steps that the seeds did not reach, and prints each. */
static inline uint32_t twin_order_missed(const twin_order_tally_t *t)
{
    uint32_t missed = 0;

    for (uint32_t k = 0; k < TWIN_ORDER_KINDS_OF_CALL; k++)
        for (uint32_t s = 0; s < TWIN_ORDER_STEPS; s++) {
            uint32_t later = TWIN_ORDER_FIRSTS[k]
                & ~TWIN_ORDER_BIT(TWIN_ORDER_RUNS) & ~(TWIN_ORDER_BIT(s + 1) - 1u);
            bool need = (TWIN_ORDER_FIRSTS[k] & TWIN_ORDER_BIT(s)) != 0;
            bool masked = need && later && !(TWIN_ORDER_LAST & TWIN_ORDER_BIT(s));

            if ((need && !t->first[k][s]) || (masked && !t->masked[k][s])) {
                printf("the seeds did not reach the %s check of %s first%s\n",
                    TWIN_ORDER_STEP_NAMES[s], TWIN_ORDER_CALL_NAMES[k],
                    t->first[k][s] ? ", with a later check of another code"
                    : "");
                missed++;
            }
        }
    return (missed);
}

#endif

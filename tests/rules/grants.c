/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: each accessor call and each column call outside its grant or its
** range traps and writes nothing, and each call inside them runs: a read
** gives the plain read, and a write changes only its cells. The same holds
** for a call by the id of a kept type, for the id of a row, the row count and
** the bit of a toggle, and for the store and the copies between the memories.
** Then, with new records and scratch bounds in the header, acc_get_location
** gives the record of a live id, and all ones for an id past the records or of
** another generation; acc_get_rows gives the row count of a table, and traps
** past the tables; acc_copy_to_private copies the bytes into the scratch
** region, and traps and writes nothing outside it. Before its trap,
** a call gives bridge.fail the code of include/bridge_check.h of its reason.
** Usage: grants-rules <acc.wat> <seeds>, then 1 row a line on the input:
**   rule          runs the rule on the accessors as the file states them.
**   rule cut <c>  first cuts <c> out of the file, so the rule must fail by its
**                 claim. A block from a line ";; cut <names>" to ";; cut end"
**                 names its cuts. The cut of a name removes the block, but
**                 keeps its lines ";;=<name> ", without that mark.
**   order         runs the order rule of tests/twin/order/twin_order.h on the
**                 accessors, the column calls, the toggle calls, acc_has and
**                 acc_get_location: each call fails the first of its checks
**                 that fail, and acc_has gives the answer of the model.
**                 BB-Native runs the same rule on its header.
**                 "order cut <c>" cuts as above.
** A store or a copy whose end is past 32 bits fails the same check as one that
** ends past its bound: it reaches no memory, and its trap has a code.
** Each reason to trap, and each edge of a call that runs, must be reached
** across the seeds, else the rule fails: a cut that the seeds do not reach
** proves nothing. The bytes past each count hold values that pass the checks,
** so a check that a later check masks still fails when it is cut.
** A column call that runs must reach each path of its copy: a whole cell, a
** loop over rows, the bytes past the last word, and a first row past 0. The
** last quarter of the calls of each seed runs with no system, as a shutdown
** does: then no row of access applies, and the check of a write still does.
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <wasm.h>
#include <wasmtime.h>

#include "fail_import.h"
#include "memo.h"
#include "rows.h"
#include "twin_order.h"

constexpr uint32_t PAGE = 65536;
constexpr uint32_t CALLS = 600;
constexpr uint32_t SPAN = 0;
constexpr uint32_t BUFFER = 64;
constexpr uint32_t MAX_TYPES = 8;
constexpr uint32_t MAX_TABLES = 4;
constexpr uint32_t GRANTS = 256;
constexpr uint32_t STRIDES = 512;
constexpr uint32_t WRITABLE = 576;
constexpr uint32_t KINDS = 640;
constexpr uint32_t ONES = 704;
constexpr uint32_t BASES = 1024;
constexpr uint32_t DATA = 1024;
constexpr uint32_t IDS = 12;
constexpr uint32_t BLOCKS = 512;
constexpr uint32_t ENTS = 640;
constexpr uint32_t OWNED = 1280;
constexpr uint32_t SCRATCH = 2048;
constexpr uint32_t TOP = 4096;
constexpr uint32_t RANGES = 3;
constexpr uint32_t AREA = 2048;
constexpr uint32_t MORE_CALLS = 200;
constexpr uint32_t RECORDS = 40000;
constexpr uint32_t MAX_RECORDS = 16;
constexpr uint32_t MORE_SCRATCH = 8192;
constexpr uint32_t PUBLISHED = 49152;

typedef struct {
    uint32_t types;
    uint32_t tables;
    uint32_t grants_on;
    uint8_t level[MAX_TYPES];
    uint32_t stride[MAX_TYPES];
    uint32_t writable[MAX_TYPES];
    uint32_t kind[MAX_TYPES];
    uint32_t one[MAX_TYPES];
    uint32_t base[MAX_TABLES][MAX_TYPES];
    uint32_t rows[MAX_TABLES];
    uint32_t ids;
    uint32_t gen[IDS];
    uint32_t block[MAX_TABLES + 1];
    uint64_t on[MAX_TABLES][MAX_TYPES];
    uint32_t cell[MAX_TYPES][IDS];
    uint64_t present[MAX_TYPES];
    uint32_t ranges;
    uint32_t range_at[RANGES];
    uint32_t range_size[RANGES];
    uint32_t lo;
    uint32_t hi;
} layout_t;

typedef struct {
    const char *name;
    uint32_t width;
    uint32_t store;
} accessor_t;

enum reason : uint8_t {
    REASON_RUNS = 0,
    REASON_SLOT,
    REASON_GRANT,
    REASON_WRITE,
    REASON_FIELD,
    REASON_ONE,
    REASON_KIND,
    REASON_TABLE,
    REASON_BASE,
    REASON_ROW,
    REASON_OWN,
    REASON_WRAP,
    REASON_FIELD_EDGE,
    REASON_ROW_EDGE,
    REASON_OWN_EDGE,
    REASON_LAST_SLOT,
    REASON_LAST_TABLE,
    REASON_NEED,
    REASON_TABLE_KIND,
    REASON_TOGGLE_KIND,
    REASON_FIRST_FIELD,
    REASON_FIRST_ROW,
    REASON_GET_WHOLE,
    REASON_SET_WHOLE,
    REASON_GET_ROWS,
    REASON_SET_ROWS,
    REASON_GET_TAIL,
    REASON_SET_TAIL,
    REASON_IDLE_SET,
    REASON_IDLE_WRITE,
    REASON_ZERO_ID,
    REASON_SPARSE_ID,
    REASON_DIRECT_ID,
    REASON_MASKED_ID,
    REASON_GEN,
    REASON_ABSENT,
    REASON_ENTITY_ROW,
    REASON_ENTITY_EDGE,
    REASON_ROWS_TABLE,
    REASON_TOGGLE_ROW,
    REASON_LOW,
    REASON_STORE_TOP,
    REASON_STORE_ACROSS,
    REASON_STORE_EDGE,
    REASON_COPY_LOW,
    REASON_COPY_TOP,
    REASON_SHARED_TO,
    REASON_SHARED_FROM,
    REASON_LOAD_ROW,
    REASON_STORE_ROW,
    REASON_STALE,
    REASON_PAST,
    REASON_LIVE_EDGE,
    REASON_SOME_ROWS,
    REASON_BELOW,
    REASON_LOW_EDGE,
    REASON_HIGH_EDGE,
    REASON_STORE_WRAP,
    REASON_COPY_WRAP,
    REASON_TO_WRAP,
    REASON_FROM_WRAP,
    REASON_COUNT
};

/*
** The code of include/bridge_check.h that the accessors give bridge.fail for
** each reason, before their trap. A reason that is no trap has none.
*/
static const uint32_t CODES[REASON_COUNT] = {
    [REASON_SLOT] = 1, [REASON_GRANT] = 21, [REASON_WRITE] = 2,
    [REASON_FIELD] = 3, [REASON_WRAP] = 3, [REASON_ONE] = 8, [REASON_KIND] = 5,
    [REASON_TABLE] = 4, [REASON_BASE] = 5, [REASON_ROW] = 6, [REASON_OWN] = 40,
    [REASON_ZERO_ID] = 7, [REASON_SPARSE_ID] = 7, [REASON_DIRECT_ID] = 7,
    [REASON_MASKED_ID] = 7, [REASON_GEN] = 7, [REASON_ABSENT] = 8,
    [REASON_LOW] = 41, [REASON_STORE_TOP] = 41, [REASON_STORE_ACROSS] = 41,
    [REASON_STORE_WRAP] = 41, [REASON_COPY_LOW] = 41, [REASON_COPY_TOP] = 41,
    [REASON_COPY_WRAP] = 41, [REASON_BELOW] = 41, [REASON_PAST] = 41,
    [REASON_SHARED_TO] = 10, [REASON_TO_WRAP] = 10, [REASON_SHARED_FROM] = 11,
    [REASON_FROM_WRAP] = 11
};

static const char *const REASONS[REASON_COUNT] = {
    "runs", "slot", "grant", "write", "field", "one", "kind", "table", "base",
    "row", "own", "wrap", "field-edge", "row-edge", "own-edge", "last-slot",
    "last-table", "need", "table-kind", "toggle-kind", "first-field",
    "first-row", "get-whole", "set-whole", "get-rows", "set-rows", "get-tail",
    "set-tail", "idle-set", "idle-write", "zero-id", "sparse-id", "direct-id",
    "masked-id", "gen", "absent", "entity-row", "entity-edge", "rows-table",
    "toggle-row", "low", "store-top", "store-across", "store-edge", "copy-low",
    "copy-top", "shared-to", "shared-from", "load-row", "store-row", "stale",
    "past", "live-edge", "some-rows", "below", "low-edge", "high-edge",
    "store-wrap", "copy-wrap", "to-wrap", "from-wrap"
};

/* The reasons and edges that the seeds must reach, for each kind of call. */
static const char ACC_NEEDS[] = "runs slot grant write field one table base "
    "row wrap field-edge row-edge first-field load-row store-row table-kind "
    "need sparse-id direct-id";
static const char COLUMN_NEEDS[] = "runs slot grant write field kind table "
    "base row own wrap field-edge row-edge own-edge last-slot last-table need "
    "table-kind toggle-kind first-field first-row get-whole set-whole "
    "get-rows set-rows get-tail set-tail idle-set idle-write";
static const char REACH_NEEDS[] = "runs entity-row entity-edge rows-table "
    "toggle-row store-top store-across store-edge copy-low copy-top shared-to "
    "shared-from store-wrap copy-wrap to-wrap from-wrap";
static const char LOCATION_NEEDS[] = "runs stale past live-edge";
static const char ROWS_NEEDS[] = "runs table last-table some-rows";
static const char COPY_NEEDS[] = "runs below past low-edge high-edge "
    "copy-wrap";

enum call_kind : uint8_t {
    CALL_ACC = 0,
    CALL_COLUMN,
    CALL_LOCATION,
    CALL_ROWS,
    CALL_COPY,
    CALL_OTHER,
    CALL_COUNT
};

static const char *const CALL_NAMES[CALL_COUNT] = {
    "accessor", "column", "location", "row count", "copy", "other"
};

static const char *const CALL_NEEDS[CALL_COUNT] = {
    ACC_NEEDS, COLUMN_NEEDS, LOCATION_NEEDS, ROWS_NEEDS, COPY_NEEDS,
    REACH_NEEDS
};

static const accessor_t ACCESSORS[] = {
    { "acc_get_u8", 1, 0 }, { "acc_get_u16", 2, 0 }, { "acc_get_32", 4, 0 },
    { "acc_get_64", 8, 0 }, { "acc_set_8", 1, 1 }, { "acc_set_16", 2, 1 },
    { "acc_set_32", 4, 1 }, { "acc_set_64", 8, 1 }
};
constexpr uint32_t ACCESSOR_COUNT = sizeof(ACCESSORS) / sizeof(ACCESSORS[0]);

static const char *const TOGGLES[3] = {
    "acc_is_on", "acc_set_toggle", "acc_next_on"
};

enum extra : uint8_t {
    EXTRA_ENTITY,
    EXTRA_ROWS,
    EXTRA_IS_ON,
    EXTRA_STORE,
    EXTRA_FROM_PRIVATE,
    EXTRA_TO_SHARED,
    EXTRA_FROM_SHARED,
    EXTRA_COUNT
};

static const char *const EXTRAS[EXTRA_COUNT] = {
    "acc_get_entity", "acc_get_rows", "acc_is_on", "acc_set_own_32",
    "acc_copy_from_private", "acc_copy_to_shared", "acc_copy_from_shared"
};

static uint64_t next(uint64_t *s)
{
    *s ^= *s << 13;
    *s ^= *s >> 7;
    *s ^= *s << 17;
    return (*s);
}

static uint32_t pick(uint64_t *s, uint32_t n)
{
    return ((uint32_t)(next(s) % n));
}

static void put32(uint8_t *m, uint32_t at, uint32_t v)
{
    memcpy(m + at, &v, 4);
}

static void put64(uint8_t *m, uint32_t at, uint64_t v)
{
    memcpy(m + at, &v, 8);
}

/*
** The cells of a kept type. A sparse set has a cell for each index, 0 in 1 of
** 4, and each cell holds the place of its value. A direct-indexed type has
** its presence bits 8 bytes before its values, and the place of the bits 16
** bytes before them. Each index up to IDS has a cell or a bit, so an index
** past the count reaches a value when the check of the count is cut.
*/
static uint32_t make_kept(layout_t *l, uint64_t *s, uint32_t k, uint32_t at)
{
    if (l->kind[k] == 2) {
        l->one[k] = at;
        at += 4 * IDS;
        for (uint32_t i = 0; i < IDS; i++) {
            if (pick(s, 4) == 0)
                continue;
            l->cell[k][i] = at;
            at += l->stride[k];
        }
        return (at);
    }
    l->one[k] = at + 16;
    l->present[k] = next(s);
    return (at + 16 + IDS * l->stride[k]);
}

/*
** The entities with a generation for each index up to IDS, a block of 8 ids
** for each table and the one past them, the owned ranges inside an area that
** holds nothing else, and the arena bounds of a copy out of the shared memory.
*/
static void make_rest(layout_t *l, uint64_t *s, uint32_t at)
{
    l->ids = 1 + pick(s, 8);
    for (uint32_t i = 0; i < IDS; i++)
        l->gen[i] = 1 + (uint32_t)(next(s) >> 33);
    for (uint32_t t = 0; t <= l->tables; t++) {
        l->block[t] = at;
        at += 64;
    }
    l->ranges = 1 + pick(s, RANGES);
    for (uint32_t i = 0; i < l->ranges; i++) {
        l->range_size[i] = 1 + pick(s, 256);
        l->range_at[i] = at + pick(s, AREA - l->range_size[i]);
    }
    l->lo = DATA + pick(s, 4096);
    l->hi = l->lo + pick(s, 8192);
}

static void make_layout(layout_t *l, uint64_t *s)
{
    static const uint32_t strides[] = { 4, 8, 12, 16, 24 };
    static const uint32_t kinds[] = { 1, 2, 3, 4, 5 };
    uint32_t at = DATA;

    memset(l, 0, sizeof(*l));
    l->types = 1 + pick(s, MAX_TYPES);
    l->tables = 1 + pick(s, MAX_TABLES);
    l->grants_on = pick(s, 8) != 0;
    for (uint32_t t = 0; t < l->tables; t++)
        l->rows[t] = pick(s, 7);
    for (uint32_t k = 0; k < l->types; k++) {
        l->level[k] = (uint8_t)pick(s, 3);
        l->stride[k] = strides[pick(s, 5)];
        l->writable[k] = pick(s, 2);
        l->kind[k] = kinds[pick(s, 5)];
        if (l->kind[k] == 2 || l->kind[k] == 4)
            at = make_kept(l, s, k, at);
        if (l->kind[k] == 5 && pick(s, 4) != 0) {
            l->one[k] = at;
            at += l->stride[k];
        }
        for (uint32_t t = 0; t < l->tables && l->kind[k] % 2 == 1
            && l->kind[k] != 5; t++) {
            if (pick(s, 4) == 0)
                continue;
            at += l->kind[k] == 3 ? 16 : 0;
            l->base[t][k] = at;
            l->on[t][k] = next(s);
            at += l->rows[t] * l->stride[k] + 8;
        }
    }
    make_rest(l, s, at);
}

/* The cells of a sparse set, and the bits of a direct-indexed or toggle type. */
static void write_bits(const layout_t *l, uint32_t k, uint8_t *shared)
{
    if (l->kind[k] == 2) {
        for (uint32_t i = 0; i < IDS; i++)
            put32(shared, l->one[k] + 4 * i, l->cell[k][i]);
    }
    if (l->kind[k] == 4) {
        put32(shared, l->one[k] - 16, l->one[k] - 8);
        put64(shared, l->one[k] - 8, l->present[k]);
    }
    for (uint32_t t = 0; t < l->tables && l->kind[k] == 3; t++) {
        if (!l->base[t][k])
            continue;
        put32(shared, l->base[t][k] - 16, l->base[t][k] - 8);
        put64(shared, l->base[t][k] - 8, l->on[t][k]);
    }
}

/* The header fields of the entities, the private copies and the ranges. */
static void write_rest(const layout_t *l, uint8_t *private, uint8_t *shared)
{
    put32(private, 4, SCRATCH);
    put32(private, 32, TOP);
    put32(private, 48, ENTS);
    put32(private, 52, l->ids);
    put32(private, 88, BLOCKS);
    put32(private, 104, OWNED);
    put32(private, 108, l->lo);
    put32(private, 112, l->hi);
    put32(private, OWNED, l->ranges);
    for (uint32_t i = 0; i < l->ranges; i++) {
        put32(private, OWNED + 4 + 8 * i, l->range_at[i]);
        put32(private, OWNED + 8 + 8 * i, l->range_size[i]);
    }
    for (uint32_t i = 0; i < IDS; i++)
        put32(shared, ENTS + 12 * i + 8, l->gen[i]);
    for (uint32_t t = 0; t <= l->tables; t++)
        put32(shared, BLOCKS + 4 * t, l->block[t]);
    for (uint32_t k = 0; k < l->types; k++)
        write_bits(l, k, shared);
}

static void write_layout(const layout_t *l, uint8_t *private, uint8_t *shared,
    uint64_t *s)
{
    memset(private, 0, PAGE);
    put32(private, 128, l->grants_on ? GRANTS : 0);
    put32(private, 40, l->types);
    put32(private, 44, l->tables);
    put32(private, 92, STRIDES);
    put32(private, 96, WRITABLE);
    put32(private, 100, KINDS);
    put32(private, 80, ONES);
    put32(private, 36, BASES);
    put32(private, 84, 0);
    for (uint32_t k = 0; k < l->types; k++) {
        private[GRANTS + k] = l->level[k];
        put32(private, STRIDES + 4 * k, l->stride[k]);
        put32(private, WRITABLE + 4 * k, l->writable[k]);
        put32(private, KINDS + 4 * k, l->kind[k]);
        put32(private, ONES + 4 * k, l->one[k]);
        for (uint32_t t = 0; t < l->tables; t++)
            put32(private, BASES + 4 * (t * l->types + k), l->base[t][k]);
    }
    for (uint32_t k = l->types; k < l->types + 2; k++) {
        private[GRANTS + k] = 2;
        put32(private, STRIDES + 4 * k, 24);
        put32(private, WRITABLE + 4 * k, 1);
        put32(private, KINDS + 4 * k, 1);
        put32(private, ONES + 4 * k, DATA);
    }
    for (uint32_t k = l->tables * l->types; k < (l->tables + 1) * l->types + 2;
        k++)
        put32(private, BASES + 4 * k, DATA);
    for (uint32_t i = DATA; i < PAGE; i++)
        shared[i] = (uint8_t)next(s);
    memset(shared, 0, DATA);
    for (uint32_t t = 0; t < l->tables; t++)
        put32(shared, 4 * t, l->rows[t]);
    put32(shared, 4 * l->tables, 8);
    write_rest(l, private, shared);
}

/* The edges that a call that runs reaches. */
static void count_runs(const layout_t *l, uint32_t slot, uint32_t table,
    uint32_t store, uint32_t *reach)
{
    reach[REASON_LAST_SLOT] += slot + 1 == l->types;
    reach[REASON_LAST_TABLE] += table + 1 == l->tables;
    reach[REASON_NEED] += l->grants_on && l->level[slot] == 1 + store;
    reach[REASON_TABLE_KIND] += l->kind[slot] == 1;
    reach[REASON_TOGGLE_KIND] += l->kind[slot] == 3;
}

/*
** The address of a call on a kept type by its id, or -1 when the call must
** trap. An index past the count is the reason only when the generation and
** the cell would pass, so its count is of the calls that a cut lets run.
*/
static int64_t id_oracle(const layout_t *l, uint32_t slot, uint64_t ab,
    uint32_t field, enum reason *why)
{
    uint32_t index = (uint32_t)ab;
    bool sparse = l->kind[slot] == 2;
    bool gen_ok = index < IDS && (uint32_t)(ab >> 32) == l->gen[index];
    bool held = index < IDS && (sparse ? l->cell[slot][index] != 0
        : ((l->present[slot] >> index) & 1) != 0);

    *why = REASON_ZERO_ID;
    if (ab == 0)
        return (-1);
    *why = gen_ok && held ? (sparse ? REASON_SPARSE_ID : REASON_DIRECT_ID)
        : REASON_MASKED_ID;
    if (index >= l->ids)
        return (-1);
    *why = REASON_GEN;
    if (!gen_ok)
        return (-1);
    *why = REASON_ABSENT;
    if (!held)
        return (-1);
    *why = REASON_RUNS;
    if (sparse)
        return ((int64_t)l->cell[slot][index] + field);
    return ((int64_t)l->one[slot] + (int64_t)index * l->stride[slot] + field);
}

/* The address of a call, or -1 when the call must trap, with its reason. */
static int64_t oracle(const layout_t *l, const accessor_t *a, uint32_t slot,
    uint64_t ab, uint32_t field, enum reason *why)
{
    uint32_t table = (uint32_t)(ab >> 32);
    uint32_t row = (uint32_t)ab;
    uint32_t base;

    *why = REASON_SLOT;
    if (slot >= l->types)
        return (-1);
    *why = REASON_GRANT;
    if (l->grants_on && l->level[slot] < 1 + a->store)
        return (-1);
    *why = REASON_WRITE;
    if (a->store && !l->writable[slot])
        return (-1);
    *why = (uint64_t)field + a->width > UINT32_MAX ? REASON_WRAP : REASON_FIELD;
    if ((uint64_t)field + a->width > l->stride[slot])
        return (-1);
    *why = REASON_ONE;
    if (l->kind[slot] == 5 && !l->one[slot])
        return (-1);
    *why = REASON_RUNS;
    if (l->kind[slot] == 5)
        return ((int64_t)l->one[slot] + field);
    if (l->kind[slot] == 2 || l->kind[slot] == 4)
        return (id_oracle(l, slot, ab, field, why));
    *why = REASON_TABLE;
    if (table >= l->tables)
        return (-1);
    base = l->base[table][slot];
    *why = REASON_BASE;
    if (base == 0)
        return (-1);
    *why = REASON_ROW;
    if (row >= l->rows[table])
        return (-1);
    *why = REASON_RUNS;
    return ((int64_t)base + (int64_t)row * l->stride[slot] + field);
}

typedef struct {
    uint32_t slot;
    uint32_t table;
    uint32_t first;
    uint32_t count;
    uint32_t field;
    uint32_t width;
    uint32_t buffer;
    uint32_t store;
} span_t;

/* The address of the first cell of a span, or -1 when the call must trap. */
static int64_t column_oracle(const layout_t *l, const span_t *c,
    enum reason *why)
{
    uint64_t base;

    *why = REASON_SLOT;
    if (c->slot >= l->types)
        return (-1);
    *why = REASON_GRANT;
    if (l->grants_on && l->level[c->slot] < 1 + c->store)
        return (-1);
    *why = REASON_WRITE;
    if (c->store && !l->writable[c->slot])
        return (-1);
    *why = (uint64_t)c->field + c->width > UINT32_MAX ? REASON_WRAP
        : REASON_FIELD;
    if ((uint64_t)c->field + c->width > l->stride[c->slot])
        return (-1);
    *why = REASON_KIND;
    if (l->kind[c->slot] != 1 && l->kind[c->slot] != 3)
        return (-1);
    *why = REASON_TABLE;
    if (c->table >= l->tables)
        return (-1);
    base = l->base[c->table][c->slot];
    *why = REASON_BASE;
    if (base == 0)
        return (-1);
    *why = REASON_ROW;
    if ((uint64_t)c->first + c->count > l->rows[c->table])
        return (-1);
    *why = REASON_OWN;
    if ((uint64_t)c->buffer + (uint64_t)c->count * c->width > PAGE)
        return (-1);
    *why = REASON_RUNS;
    return ((int64_t)(base + (uint64_t)c->first * l->stride[c->slot]
        + c->field));
}

typedef struct {
    wasm_engine_t *engine;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_memory_t mem[3];
    wasmtime_instance_t instance;
    wasmtime_func_t func[ACCESSOR_COUNT];
    wasmtime_func_t column[2];
    wasmtime_func_t toggle[3];
    wasmtime_func_t has;
    uint32_t failed;
    wasmtime_func_t extra[EXTRA_COUNT];
    wasmtime_func_t more[3];
} world_t;

/* Returns 1 when a trap gave another code than the code of its reason. */
static int named(const world_t *w, enum reason why, uint64_t seed,
    const char *what)
{
    if (w->failed == CODES[why])
        return (0);
    return (memo_say("seed %llu: %s trapped with the code %u, and its reason %s "
        "has the code %u\n", (unsigned long long)seed, what, w->failed,
        REASONS[why], CODES[why]), 1);
}

static int open_world(world_t *w, const char *text, size_t size)
{
    wasm_byte_vec_t bin = {};
    wasmtime_module_t *module = nullptr;
    wasmtime_extern_t imports[4];
    wasmtime_extern_t ext;
    wasm_trap_t *trap = nullptr;
    wasm_limits_t limits = { 1, 1 };
    wasm_memorytype_t *type;
    wasmtime_error_t *error = wasmtime_wat2wasm(text, size, &bin);

    if (error)
        return (wasmtime_error_delete(error), memo_say("grants-rules: bad text\n"),
            1);
    w->engine = wasm_engine_new();
    w->store = wasmtime_store_new(w->engine, nullptr, nullptr);
    w->ctx = wasmtime_store_context(w->store);
    error = wasmtime_module_new(w->engine, (uint8_t *)bin.data, bin.size,
        &module);
    wasm_byte_vec_delete(&bin);
    if (error)
        return (wasmtime_error_delete(error), 1);
    type = wasm_memorytype_new(&limits);
    for (int i = 0; i < 3; i++) {
        if (wasmtime_memory_new(w->ctx, type, &w->mem[i]))
            return (1);
        imports[i].kind = WASMTIME_EXTERN_MEMORY;
        imports[i].of.memory = w->mem[i];
    }
    wasm_memorytype_delete(type);
    define_fail(w->ctx, &w->failed, &imports[3]);
    if (wasmtime_instance_new(w->ctx, module, imports, 4, &w->instance, &trap)
        || trap)
        return (memo_say("grants-rules: no instance\n"), 1);
    wasmtime_module_delete(module);
    for (uint32_t i = 0; i < ACCESSOR_COUNT; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance,
                ACCESSORS[i].name, strlen(ACCESSORS[i].name), &ext))
            return (memo_say("grants-rules: no %s\n", ACCESSORS[i].name), 1);
        w->func[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    for (uint32_t i = 0; i < 2; i++) {
        const char *name = i ? "acc_column_set" : "acc_column_get";

        if (!wasmtime_instance_export_get(w->ctx, &w->instance, name,
                strlen(name), &ext))
            return (memo_say("grants-rules: no %s\n", name), 1);
        w->column[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    for (uint32_t i = 0; i < 3; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance, TOGGLES[i],
                strlen(TOGGLES[i]), &ext))
            return (memo_say("grants-rules: no %s\n", TOGGLES[i]), 1);
        w->toggle[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    if (!wasmtime_instance_export_get(w->ctx, &w->instance, "acc_has", 7,
            &ext))
        return (memo_say("grants-rules: no acc_has\n"), 1);
    w->has = ext.of.func;
    wasmtime_extern_delete(&ext);
    for (uint32_t i = 0; i < EXTRA_COUNT; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance, EXTRAS[i],
                strlen(EXTRAS[i]), &ext))
            return (memo_say("grants-rules: no %s\n", EXTRAS[i]), 1);
        w->extra[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    for (uint32_t i = 0; i < 3; i++) {
        static const char *const names[3] = {
            "acc_get_location", "acc_get_rows", "acc_copy_to_private"
        };

        if (!wasmtime_instance_export_get(w->ctx, &w->instance, names[i],
                strlen(names[i]), &ext))
            return (memo_say("grants-rules: no %s\n", names[i]), 1);
        w->more[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    return (0);
}

/* Returns 1 when the call trapped. */
static int call(world_t *w, uint32_t i, uint32_t slot, uint64_t ab,
    uint32_t field, uint64_t v, uint64_t *out)
{
    wasmtime_val_t args[4];
    wasmtime_val_t result;
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;
    const accessor_t *a = &ACCESSORS[i];

    args[0].kind = WASMTIME_I32;
    args[0].of.i32 = (int32_t)slot;
    args[1].kind = WASMTIME_I64;
    args[1].of.i64 = (int64_t)ab;
    args[2].kind = WASMTIME_I32;
    args[2].of.i32 = (int32_t)field;
    args[3].kind = a->width == 8 ? WASMTIME_I64 : WASMTIME_I32;
    if (a->width == 8)
        args[3].of.i64 = (int64_t)v;
    else
        args[3].of.i32 = (int32_t)v;
    w->failed = 0;
    error = wasmtime_func_call(w->ctx, &w->func[i], args, a->store ? 4 : 3,
        &result, a->store ? 0 : 1, &trap);
    if (error) {
        wasmtime_error_delete(error);
        return (1);
    }
    if (trap) {
        wasm_trap_delete(trap);
        return (1);
    }
    if (!a->store)
        *out = result.kind == WASMTIME_I64 ? (uint64_t)result.of.i64
            : (uint64_t)(uint32_t)result.of.i32;
    return (0);
}

static uint8_t before_shared[PAGE];
static uint8_t before_private[PAGE];
static uint8_t before_own[PAGE];

typedef struct {
    world_t *w;
    layout_t l;
    uint64_t s;
    uint64_t seed;
    uint8_t *shared;
    uint8_t *private;
    uint8_t *own;
    uint32_t *acc_reach;
    uint32_t *column_reach;
    uint32_t *extra_reach;
    uint32_t (*reach)[REASON_COUNT];
} seed_t;

/* A field near 2^32 in 1 call of 16, so a check that wraps lets it run. */
static uint32_t pick_field(seed_t *e, uint32_t slot)
{
    if (pick(&e->s, 16) == 0)
        return (UINT32_MAX - pick(&e->s, 8));
    return (pick(&e->s, slot < e->l.types ? e->l.stride[slot] + 2 : 26));
}

/*
** The location of a call: a table and a row, or for a kept type an id. An id
** has an index up to 3 past the count, the generation of its index in 7 of 8,
** and is 0 in 1 of 16.
*/
static uint64_t make_location(seed_t *e, uint32_t slot, uint32_t table,
    uint32_t row)
{
    uint32_t index;
    uint32_t gen;

    if (slot >= e->l.types || (e->l.kind[slot] != 2 && e->l.kind[slot] != 4))
        return (((uint64_t)table << 32) | row);
    if (pick(&e->s, 16) == 0)
        return (0);
    index = pick(&e->s, e->l.ids + 3);
    gen = e->l.gen[index] + (pick(&e->s, 8) == 0);
    return (((uint64_t)gen << 32) | index);
}

static int check_acc(seed_t *e)
{
    uint32_t i = pick(&e->s, ACCESSOR_COUNT);
    const accessor_t *a = &ACCESSORS[i];
    uint32_t slot = pick(&e->s, e->l.types + 2);
    uint32_t table = pick(&e->s, e->l.tables + 1);
    uint32_t row = pick(&e->s, 8);
    uint32_t field = pick_field(e, slot);
    uint64_t ab = make_location(e, slot, table, row);
    uint64_t v = next(&e->s);
    uint64_t got = 0;
    uint64_t want = 0;
    uint64_t mask = a->width == 8 ? ~0ull : (1ull << (8 * a->width)) - 1;
    enum reason why;
    int64_t at = oracle(&e->l, a, slot, ab, field, &why);
    int trapped;

    memcpy(before_shared, e->shared, PAGE);
    memcpy(before_private, e->private, PAGE);
    trapped = call(e->w, i, slot, ab, field, v, &got);
    if (at < 0 && !trapped)
        return (memo_say("seed %llu: %s slot %u location %llx field %u ran "
            "outside its grant or range\n", (unsigned long long)e->seed,
            a->name, slot, (unsigned long long)ab, field), 1);
    if (at >= 0 && trapped)
        return (memo_say("seed %llu: %s slot %u location %llx field %u "
            "trapped inside its grant\n", (unsigned long long)e->seed,
            a->name, slot, (unsigned long long)ab, field), 1);
    if (at < 0 && named(e->w, why, e->seed, a->name))
        return (1);
    e->acc_reach[why]++;
    if (at >= 0 && e->l.kind[slot] % 2 == 1 && e->l.kind[slot] != 5) {
        e->acc_reach[REASON_FIELD_EDGE] += field + a->width
            == e->l.stride[slot];
        e->acc_reach[REASON_ROW_EDGE] += row + 1 == e->l.rows[table];
        e->acc_reach[a->store ? REASON_STORE_ROW : REASON_LOAD_ROW] += row > 0;
        e->acc_reach[REASON_TABLE_KIND] += e->l.kind[slot] == 1;
    }
    e->acc_reach[REASON_NEED] += at >= 0 && e->l.grants_on
        && e->l.level[slot] == 1 + a->store;
    e->acc_reach[REASON_FIRST_FIELD] += at >= 0 && field == 0;
    if (at >= 0 && a->store)
        memcpy(before_shared + at, &v, a->width);
    if (at >= 0 && !a->store) {
        memcpy(&want, before_shared + at, a->width);
        if ((got & mask) != (want & mask))
            return (memo_say("seed %llu: %s gave %llx, the plain read is %llx\n",
                (unsigned long long)e->seed, a->name,
                (unsigned long long)got, (unsigned long long)want), 1);
    }
    if (memcmp(before_shared, e->shared, PAGE) != 0
        || memcmp(before_private, e->private, PAGE) != 0)
        return (memo_say("seed %llu: %s slot %u changed memory it may not "
            "change\n", (unsigned long long)e->seed, a->name, slot), 1);
    return (0);
}

/* Whether a span of the slot and table passes each check of the layout. */
static bool span_fits(const layout_t *l, uint32_t slot, uint32_t table,
    uint32_t store)
{
    return ((l->kind[slot] == 1 || l->kind[slot] == 3)
        && l->base[table][slot] != 0
        && (!l->grants_on || l->level[slot] >= 1 + store)
        && (!store || l->writable[slot]));
}

/*
** A span inside each check, when the layout has one: then in 1 span of 2, 1
** value at its edge, and in 1 of 4 of these, 1 past it. Thus the seeds reach
** each edge, and a cut by 1 of a check fails.
*/
static void aim_span(seed_t *e, span_t *c)
{
    uint32_t n = e->l.types * e->l.tables;
    uint32_t at = pick(&e->s, n);
    uint32_t stride;
    uint32_t rows;
    uint32_t past;

    for (uint32_t i = 0; i < n; i++) {
        uint32_t k = (at + i) % n;

        if (!span_fits(&e->l, k % e->l.types, k / e->l.types, c->store))
            continue;
        c->slot = k % e->l.types;
        c->table = k / e->l.types;
        stride = e->l.stride[c->slot];
        rows = e->l.rows[c->table];
        c->width = 1 + pick(&e->s, stride);
        c->field = pick(&e->s, stride - c->width + 1);
        c->first = pick(&e->s, rows + 1);
        c->count = pick(&e->s, rows - c->first + 1);
        past = pick(&e->s, 4) == 0;
        if (pick(&e->s, 2) == 0)
            c->field = stride - c->width + past;
        else if (pick(&e->s, 2) == 0)
            c->first = rows - c->count + past;
        return;
    }
}

static void make_span(seed_t *e, span_t *c)
{
    uint32_t stride;
    uint32_t rows;
    uint64_t size;

    c->store = pick(&e->s, 2);
    c->slot = pick(&e->s, e->l.types + 2);
    c->table = pick(&e->s, e->l.tables + 1);
    stride = c->slot < e->l.types ? e->l.stride[c->slot] : 24;
    rows = c->table < e->l.tables ? e->l.rows[c->table] : 8;
    c->field = pick_field(e, c->slot);
    c->width = pick(&e->s, 4) == 0 ? stride : 1 + pick(&e->s, stride + 1);
    if (c->field > stride)
        c->width = 1 + pick(&e->s, 8);
    c->first = pick(&e->s, rows + 2);
    c->count = pick(&e->s, rows + 2);
    size = (uint64_t)c->count * c->width;
    c->buffer = BUFFER + pick(&e->s, 1024);
    if (pick(&e->s, 2) == 0)
        aim_span(e, c);
    size = (uint64_t)c->count * c->width;
    if (pick(&e->s, 4) == 0 && size)
        c->buffer = (uint32_t)(PAGE - size) - 1 + pick(&e->s, 3);
}

/*
** The paths of the copy that a column call that runs takes: 1 block for a
** whole cell, else a loop over the rows with the bytes past each word. A cut
** of a path changes cells only when the span has 2 rows or more.
*/
static void count_copy(const layout_t *l, const span_t *c, uint32_t *reach)
{
    bool looped = c->width != l->stride[c->slot];

    reach[REASON_FIRST_ROW] += c->first > 0 && c->count > 0;
    reach[c->store ? REASON_SET_WHOLE : REASON_GET_WHOLE] += !looped
        && c->count > 1;
    reach[c->store ? REASON_SET_ROWS : REASON_GET_ROWS] += looped
        && c->count > 1;
    reach[c->store ? REASON_SET_TAIL : REASON_GET_TAIL] += looped
        && c->count > 0 && c->width % 4 != 0;
    reach[REASON_IDLE_SET] += !l->grants_on && c->store;
}

/* The cells that a column call that runs reads or writes. */
static void column_effect(const seed_t *e, const span_t *c, int64_t at)
{
    uint32_t stride = e->l.stride[c->slot];

    for (uint32_t i = 0; i < c->count; i++) {
        if (c->store)
            memcpy(before_shared + at + (int64_t)i * stride,
                before_own + c->buffer + i * c->width, c->width);
        else
            memcpy(before_own + c->buffer + i * c->width,
                before_shared + at + (int64_t)i * stride, c->width);
    }
}

static int check_column(seed_t *e)
{
    span_t c;
    enum reason why;
    int64_t at;
    wasmtime_val_t args[2];
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;
    int trapped;

    make_span(e, &c);
    at = column_oracle(&e->l, &c, &why);
    memcpy(e->own + SPAN, &c, 24);
    memcpy(before_shared, e->shared, PAGE);
    memcpy(before_private, e->private, PAGE);
    memcpy(before_own, e->own, PAGE);
    args[0].kind = WASMTIME_I32;
    args[0].of.i32 = (int32_t)SPAN;
    args[1].kind = WASMTIME_I32;
    args[1].of.i32 = (int32_t)c.buffer;
    e->w->failed = 0;
    error = wasmtime_func_call(e->w->ctx, &e->w->column[c.store], args, 2,
        nullptr, 0, &trap);
    trapped = error || trap;
    if (error)
        wasmtime_error_delete(error);
    if (trap)
        wasm_trap_delete(trap);
    if (at < 0 && !trapped)
        return (memo_say("seed %llu: column %s slot %u table %u first %u count "
            "%u field %u width %u buffer %u ran outside its grant or range\n",
            (unsigned long long)e->seed, c.store ? "set" : "get", c.slot,
            c.table, c.first, c.count, c.field, c.width, c.buffer), 1);
    if (at >= 0 && trapped)
        return (memo_say("seed %llu: column %s slot %u table %u first %u count "
            "%u field %u width %u buffer %u trapped inside its grant\n",
            (unsigned long long)e->seed, c.store ? "set" : "get", c.slot,
            c.table, c.first, c.count, c.field, c.width, c.buffer), 1);
    if (at < 0 && named(e->w, why, e->seed, c.store ? "column set"
            : "column get"))
        return (1);
    e->column_reach[why]++;
    e->column_reach[REASON_IDLE_WRITE] += at < 0 && why == REASON_WRITE
        && !e->l.grants_on;
    if (at >= 0) {
        count_runs(&e->l, c.slot, c.table, c.store, e->column_reach);
        count_copy(&e->l, &c, e->column_reach);
        e->column_reach[REASON_FIELD_EDGE] += c.field + c.width
            == e->l.stride[c.slot];
        e->column_reach[REASON_ROW_EDGE] += c.first + c.count
            == e->l.rows[c.table];
        e->column_reach[REASON_FIRST_FIELD] += c.field == 0;
        e->column_reach[REASON_OWN_EDGE] += c.count
            && c.buffer + c.count * c.width == PAGE;
        column_effect(e, &c, at);
    }
    if (memcmp(before_shared, e->shared, PAGE) != 0
        || memcmp(before_private, e->private, PAGE) != 0
        || memcmp(before_own, e->own, PAGE) != 0)
        return (memo_say("seed %llu: column %s slot %u gave other cells than "
            "its span\n", (unsigned long long)e->seed,
            c.store ? "set" : "get", c.slot), 1);
    return (0);
}

/* The arguments of a call of the other accessors: 3 numbers of 32 bits. */
typedef struct {
    enum extra which;
    uint32_t arg[3];
    uint32_t args;
} extra_t;

/* The answer of an accessor that the oracle states, with its reason. */
typedef struct {
    enum reason why;
    bool traps;
    uint64_t result;
} want_t;

/* Returns 1 when the call trapped. */
static int call_extra(world_t *w, const extra_t *c, bool answers,
    uint64_t *out)
{
    wasmtime_val_t args[3];
    wasmtime_val_t result;
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;

    for (uint32_t i = 0; i < c->args; i++) {
        args[i].kind = WASMTIME_I32;
        args[i].of.i32 = (int32_t)c->arg[i];
    }
    w->failed = 0;
    error = wasmtime_func_call(w->ctx, &w->extra[c->which], args, c->args,
        &result, answers ? 1 : 0, &trap);
    if (error)
        wasmtime_error_delete(error);
    if (trap)
        wasm_trap_delete(trap);
    if (error || trap)
        return (1);
    if (answers)
        *out = result.kind == WASMTIME_I64 ? (uint64_t)result.of.i64
            : (uint64_t)(uint32_t)result.of.i32;
    return (0);
}

static uint32_t rows_of(const layout_t *l, uint32_t table)
{
    return (table < l->tables ? l->rows[table] : 8);
}

/* An id of a row, and the row count, each with the check of its table. */
static void want_entity(const seed_t *e, const extra_t *c, want_t *w)
{
    const layout_t *l = &e->l;
    uint32_t table = c->arg[0];
    uint32_t row = c->arg[1];

    w->traps = true;
    w->why = REASON_TABLE;
    if (table >= l->tables)
        return;
    w->why = REASON_ENTITY_ROW;
    if (row >= l->rows[table])
        return;
    w->traps = false;
    w->why = REASON_RUNS;
    memcpy(&w->result, before_shared + l->block[table] + 8 * row, 8);
}

static void want_rows(const seed_t *e, const extra_t *c, want_t *w)
{
    w->traps = c->arg[0] >= e->l.tables;
    w->why = w->traps ? REASON_ROWS_TABLE : REASON_RUNS;
    if (!w->traps)
        w->result = e->l.rows[c->arg[0]];
}

/* The bit of a row of a toggle, after the checks of $toggle_column. */
static void want_is_on(const seed_t *e, const extra_t *c, want_t *w)
{
    const layout_t *l = &e->l;
    uint32_t slot = c->arg[0];
    uint32_t table = c->arg[1];
    uint32_t row = c->arg[2];

    w->traps = true;
    w->why = REASON_SLOT;
    if (slot >= l->types)
        return;
    w->why = REASON_GRANT;
    if (l->grants_on && l->level[slot] < 1)
        return;
    w->why = REASON_KIND;
    if (l->kind[slot] != 3)
        return;
    w->why = REASON_TABLE;
    if (table >= l->tables)
        return;
    w->why = REASON_BASE;
    if (!l->base[table][slot])
        return;
    w->why = REASON_TOGGLE_ROW;
    if (row >= l->rows[table])
        return;
    w->traps = false;
    w->why = REASON_RUNS;
    w->result = (l->on[table][slot] >> (row & 63)) & 1;
}

/*
** A store of 4 bytes to the private memory: below the published table, and
** from the scratch arena, or at the 2 fields that a module writes.
*/
static void want_store(const extra_t *c, want_t *w)
{
    uint64_t at = c->arg[0];

    w->traps = true;
    w->why = at + 4 > UINT32_MAX ? REASON_STORE_WRAP : REASON_STORE_TOP;
    if (at >= TOP)
        return;
    w->why = REASON_STORE_ACROSS;
    if (at + 4 > TOP)
        return;
    w->why = REASON_LOW;
    if (at < SCRATCH && at != 12 && at != 24)
        return;
    w->traps = false;
    w->why = at + 4 == TOP ? REASON_STORE_EDGE : REASON_RUNS;
    memcpy(before_private + at, &c->arg[1], 4);
}

/* A copy of the private scratch region into the own memory. */
static void want_from_private(const extra_t *c, want_t *w)
{
    uint64_t to = c->arg[0];
    uint64_t from = c->arg[1];
    uint64_t len = c->arg[2];

    w->traps = true;
    w->why = REASON_COPY_LOW;
    if (from < SCRATCH)
        return;
    w->why = from + len > UINT32_MAX ? REASON_COPY_WRAP : REASON_COPY_TOP;
    if (from + len > TOP)
        return;
    w->why = REASON_OWN;
    if (to + len > PAGE)
        return;
    w->traps = false;
    w->why = REASON_RUNS;
    memmove(before_own + to, before_private + from, len);
}

/* A copy of the own memory into 1 owned range of the shared memory. */
static void want_to_shared(const seed_t *e, const extra_t *c, want_t *w)
{
    const layout_t *l = &e->l;
    uint64_t to = c->arg[0];
    uint64_t from = c->arg[1];
    uint64_t len = c->arg[2];
    bool inside = false;
    bool starts = false;
    uint64_t end;

    for (uint32_t i = 0; i < l->ranges; i++) {
        end = (uint64_t)l->range_at[i] + l->range_size[i];
        starts |= l->range_at[i] <= to && to < end;
        inside |= l->range_at[i] <= to && to + len <= end;
    }
    w->traps = true;
    w->why = starts && to + len > UINT32_MAX ? REASON_TO_WRAP
        : REASON_SHARED_TO;
    if (!inside)
        return;
    w->why = REASON_OWN;
    if (from + len > PAGE)
        return;
    w->traps = false;
    w->why = REASON_RUNS;
    memmove(before_shared + to, before_own + from, len);
}

/* A copy of the shared memory, inside the arena bounds, into the own memory. */
static void want_from_shared(const seed_t *e, const extra_t *c, want_t *w)
{
    uint64_t to = c->arg[0];
    uint64_t from = c->arg[1];
    uint64_t len = c->arg[2];

    w->traps = true;
    w->why = from >= e->l.lo && from + len > UINT32_MAX ? REASON_FROM_WRAP
        : REASON_SHARED_FROM;
    if (from < e->l.lo || from + len > e->l.hi)
        return;
    w->why = REASON_OWN;
    if (to + len > PAGE)
        return;
    w->traps = false;
    w->why = REASON_RUNS;
    memmove(before_own + to, before_shared + from, len);
}

/* A toggle that passes the checks of its column, when the layout has one. */
static void aim_toggle(seed_t *e, extra_t *c)
{
    const layout_t *l = &e->l;
    uint32_t n = l->types * l->tables;
    uint32_t at = pick(&e->s, n);

    for (uint32_t i = 0; i < n; i++) {
        uint32_t k = (at + i) % n;
        uint32_t slot = k % l->types;
        uint32_t table = k / l->types;

        if (l->kind[slot] != 3 || !l->base[table][slot]
            || (l->grants_on && l->level[slot] < 1))
            continue;
        c->arg[0] = slot;
        c->arg[1] = table;
        c->arg[2] = pick(&e->s, l->rows[table] + 2);
        return;
    }
}

/* An address of a store: at the edge, across it, past it, low, or at 2^32. */
static uint32_t store_at(seed_t *e)
{
    switch (pick(&e->s, 7)) {
    case 0:
        return (TOP - 4);
    case 1:
        return (TOP - 3 + pick(&e->s, 3));
    case 2:
        return (TOP + pick(&e->s, 64));
    case 3:
        return (pick(&e->s, 2) ? 12 : 24);
    case 4:
        return (SCRATCH - 1 - pick(&e->s, 64));
    case 5:
        return (UINT32_MAX - pick(&e->s, 4));
    default:
        return (SCRATCH + pick(&e->s, TOP - SCRATCH - 3));
    }
}

/* A start of a span of len bytes about the bounds lo and hi. */
static uint32_t span_at(seed_t *e, uint32_t lo, uint32_t hi, uint32_t len)
{
    switch (pick(&e->s, 5)) {
    case 0:
        return (lo);
    case 1:
        return (lo - 1 - pick(&e->s, 8));
    case 2:
        return (hi - len);
    case 3:
        return (hi - len + 1 + pick(&e->s, 8));
    default:
        return (lo + pick(&e->s, hi - lo + 1));
    }
}

/*
** A length that ends the copy past 32 bits, in 1 copy of 8. Its sum in 32 bits
** is at most the start, so a check that wraps lets the copy run.
*/
static uint32_t wrap_len(seed_t *e, uint32_t at, uint32_t len)
{
    if (!at || pick(&e->s, 8) != 0)
        return (len);
    return (UINT32_MAX - at + 1 + pick(&e->s, at < 64 ? at : 64));
}

static void make_copy(seed_t *e, extra_t *c, uint32_t len)
{
    const layout_t *l = &e->l;
    uint32_t r = pick(&e->s, l->ranges);
    uint32_t bound = 1;

    c->arg[0] = BUFFER + pick(&e->s, 1024);
    if (c->which == EXTRA_FROM_PRIVATE)
        c->arg[1] = span_at(e, SCRATCH, TOP, len);
    else if (c->which == EXTRA_FROM_SHARED)
        c->arg[1] = span_at(e, l->lo, l->hi, len);
    else {
        bound = 0;
        c->arg[0] = span_at(e, l->range_at[r], l->range_at[r]
            + l->range_size[r], len);
        c->arg[1] = BUFFER + pick(&e->s, 1024);
    }
    c->arg[2] = wrap_len(e, c->arg[bound], len);
}

static void make_extra(seed_t *e, extra_t *c)
{
    const layout_t *l = &e->l;
    uint32_t len = pick(&e->s, 64);

    memset(c, 0, sizeof(*c));
    c->which = (enum extra)pick(&e->s, EXTRA_COUNT);
    c->args = 3;
    if (c->which == EXTRA_ENTITY || c->which == EXTRA_ROWS) {
        c->args = c->which == EXTRA_ENTITY ? 2 : 1;
        c->arg[0] = pick(&e->s, l->tables + 2);
        c->arg[1] = pick(&e->s, rows_of(l, c->arg[0]) + 2);
    } else if (c->which == EXTRA_IS_ON) {
        c->arg[0] = pick(&e->s, l->types + 1);
        c->arg[1] = pick(&e->s, l->tables + 1);
        c->arg[2] = pick(&e->s, 8);
        if (pick(&e->s, 4) != 0)
            aim_toggle(e, c);
    } else if (c->which == EXTRA_STORE) {
        c->args = 2;
        c->arg[0] = store_at(e);
        c->arg[1] = (uint32_t)next(&e->s);
    } else
        make_copy(e, c, len);
}

static void want_extra(const seed_t *e, const extra_t *c, want_t *w)
{
    memset(w, 0, sizeof(*w));
    if (c->which == EXTRA_ENTITY)
        want_entity(e, c, w);
    else if (c->which == EXTRA_ROWS)
        want_rows(e, c, w);
    else if (c->which == EXTRA_IS_ON)
        want_is_on(e, c, w);
    else if (c->which == EXTRA_STORE)
        want_store(c, w);
    else if (c->which == EXTRA_FROM_PRIVATE)
        want_from_private(c, w);
    else if (c->which == EXTRA_TO_SHARED)
        want_to_shared(e, c, w);
    else
        want_from_shared(e, c, w);
}

/*
** Each other accessor: a call outside its bounds traps and writes nothing,
** and a call inside them gives the plain read or makes the plain copy.
*/
static int check_extra(seed_t *e)
{
    extra_t c;
    want_t w;
    uint64_t got = 0;
    bool answers;
    int trapped;

    make_extra(e, &c);
    answers = c.which <= EXTRA_IS_ON;
    memcpy(before_shared, e->shared, PAGE);
    memcpy(before_private, e->private, PAGE);
    memcpy(before_own, e->own, PAGE);
    want_extra(e, &c, &w);
    trapped = call_extra(e->w, &c, answers, &got);
    if (w.traps != (trapped != 0))
        return (memo_say("seed %llu: %s %u %u %u %s\n",
            (unsigned long long)e->seed, EXTRAS[c.which], c.arg[0], c.arg[1],
            c.arg[2], trapped ? "trapped inside its bounds"
            : "ran outside its bounds"), 1);
    if (w.traps && c.which >= EXTRA_STORE && named(e->w, w.why, e->seed,
        EXTRAS[c.which]))
        return (1);
    e->extra_reach[w.why]++;
    e->extra_reach[REASON_ENTITY_EDGE] += c.which == EXTRA_ENTITY && !w.traps
        && c.arg[1] + 1 == e->l.rows[c.arg[0]];
    e->extra_reach[REASON_RUNS] += w.why == REASON_STORE_EDGE;
    if (!w.traps && answers && got != w.result)
        return (memo_say("seed %llu: %s gave %llx, the plain read is %llx\n",
            (unsigned long long)e->seed, EXTRAS[c.which],
            (unsigned long long)got, (unsigned long long)w.result), 1);
    if (memcmp(before_shared, e->shared, PAGE) != 0
        || memcmp(before_private, e->private, PAGE) != 0
        || memcmp(before_own, e->own, PAGE) != 0)
        return (memo_say("seed %llu: %s %u %u %u changed other bytes than its "
            "own\n", (unsigned long long)e->seed, EXTRAS[c.which], c.arg[0],
            c.arg[1], c.arg[2]), 1);
    return (0);
}

typedef struct {
    uint32_t count;
    uint32_t scratch;
    uint32_t published;
} more_t;

/*
** The records of the entities, the scratch region and the published table.
** The 2 records past the count hold a generation that the ids past the count
** state, so a check of the count that is cut lets such an id through.
*/
static void write_more(seed_t *e, more_t *m)
{
    m->count = 1 + pick(&e->s, MAX_RECORDS);
    m->scratch = MORE_SCRATCH + 8 * pick(&e->s, 512);
    m->published = PUBLISHED + 8 * pick(&e->s, 1024);
    put32(e->private, 4, m->scratch);
    put32(e->private, 32, m->published);
    put32(e->private, 48, RECORDS);
    put32(e->private, 52, m->count);
    for (uint32_t i = 0; i < 3 * (m->count + 2); i++)
        put32(e->shared, RECORDS + 4 * i, (uint32_t)next(&e->s));
}

/* Returns 1 when the call trapped. */
static int call_more(seed_t *e, uint32_t i, const wasmtime_val_t *args,
    size_t count, wasmtime_val_t *result)
{
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;
    int trapped;

    e->w->failed = 0;
    error = wasmtime_func_call(e->w->ctx, &e->w->more[i], args, count, result,
        result ? 1 : 0, &trap);
    trapped = error || trap;
    if (error)
        wasmtime_error_delete(error);
    if (trap)
        wasm_trap_delete(trap);
    return (trapped);
}

/* A live id, the live id of the last record, an id past them, or a stale id. */
static int check_location(seed_t *e, const more_t *m)
{
    uint32_t kind = pick(&e->s, 4);
    uint32_t index = kind == 1 ? m->count + pick(&e->s, 2)
        : kind == 2 ? m->count - 1 : pick(&e->s, m->count);
    uint32_t rec = RECORDS + 12 * index;
    uint32_t gen;
    uint32_t table;
    uint32_t row;
    uint64_t want = UINT64_MAX;
    uint64_t got;
    enum reason why = REASON_RUNS;
    wasmtime_val_t arg;
    wasmtime_val_t result;

    memcpy(&gen, e->shared + rec + 8, 4);
    memcpy(&table, e->shared + rec, 4);
    memcpy(&row, e->shared + rec + 4, 4);
    if (kind == 3)
        gen ^= 1u << pick(&e->s, 32);
    if (index >= m->count)
        why = REASON_PAST;
    else if (kind == 3)
        why = REASON_STALE;
    else
        want = ((uint64_t)table << 32) | row;
    arg.kind = WASMTIME_I64;
    arg.of.i64 = (int64_t)(((uint64_t)gen << 32) | index);
    if (call_more(e, 0, &arg, 1, &result))
        return (memo_say("seed %llu: acc_get_location of index %u trapped\n",
            (unsigned long long)e->seed, index), 1);
    got = (uint64_t)result.of.i64;
    if (got != want)
        return (memo_say("seed %llu: acc_get_location of index %u of %u gave "
            "%llx, and the rule gives %llx\n", (unsigned long long)e->seed,
            index, m->count, (unsigned long long)got,
            (unsigned long long)want), 1);
    e->reach[CALL_LOCATION][why]++;
    e->reach[CALL_LOCATION][REASON_LIVE_EDGE] += why == REASON_RUNS
        && index + 1 == m->count;
    return (0);
}

/* A table of the layout, or 1 of the 2 tables past them. */
static int check_rows(seed_t *e)
{
    uint32_t table = pick(&e->s, e->l.tables + 2);
    bool runs = table < e->l.tables;
    wasmtime_val_t arg;
    wasmtime_val_t result;
    int trapped;

    arg.kind = WASMTIME_I32;
    arg.of.i32 = (int32_t)table;
    trapped = call_more(e, 1, &arg, 1, &result);
    if (trapped == runs)
        return (memo_say("seed %llu: acc_get_rows of table %u of %u %s\n",
            (unsigned long long)e->seed, table, e->l.tables,
            runs ? "trapped" : "ran"), 1);
    if (runs && (uint32_t)result.of.i32 != e->l.rows[table])
        return (memo_say("seed %llu: acc_get_rows of table %u gave %u, and "
            "the table has %u rows\n", (unsigned long long)e->seed, table,
            (uint32_t)result.of.i32, e->l.rows[table]), 1);
    e->reach[CALL_ROWS][runs ? REASON_RUNS : REASON_TABLE]++;
    e->reach[CALL_ROWS][REASON_LAST_TABLE] += runs
        && table + 1 == e->l.tables;
    e->reach[CALL_ROWS][REASON_SOME_ROWS] += runs && e->l.rows[table] > 0;
    return (0);
}

/*
** A copy inside the scratch region, at 1 of its 2 edges, past 1 of them, or
** with an end past 32 bits.
*/
static int check_copy(seed_t *e, const more_t *m)
{
    uint32_t kind = pick(&e->s, 6);
    uint32_t len = 1 + pick(&e->s, 256);
    uint32_t from = pick(&e->s, PAGE - len + 1);
    uint32_t to = m->scratch + pick(&e->s, m->published - m->scratch - len + 1);
    enum reason why = REASON_RUNS;
    wasmtime_val_t args[3];
    int trapped;

    if (kind == 1)
        to = m->scratch - 1 - pick(&e->s, 64);
    else if (kind == 2)
        to = m->published - len + 1 + pick(&e->s, 64);
    else if (kind == 3)
        to = m->scratch;
    else if (kind == 4)
        to = m->published - len;
    else if (kind == 5)
        len = UINT32_MAX - to + len;
    if (to < m->scratch)
        why = REASON_BELOW;
    else if ((uint64_t)to + len > UINT32_MAX)
        why = REASON_COPY_WRAP;
    else if ((uint64_t)to + len > m->published)
        why = REASON_PAST;
    for (int i = 0; i < 3; i++)
        args[i].kind = WASMTIME_I32;
    args[0].of.i32 = (int32_t)to;
    args[1].of.i32 = (int32_t)from;
    args[2].of.i32 = (int32_t)len;
    memcpy(before_shared, e->shared, PAGE);
    memcpy(before_private, e->private, PAGE);
    memcpy(before_own, e->own, PAGE);
    trapped = call_more(e, 2, args, 3, nullptr);
    if (trapped == (why == REASON_RUNS))
        return (memo_say("seed %llu: acc_copy_to_private to %u of %u bytes, "
            "with the region %u to %u, %s\n", (unsigned long long)e->seed, to,
            len, m->scratch, m->published, trapped ? "trapped" : "ran"), 1);
    if (trapped && named(e->w, why, e->seed, "acc_copy_to_private"))
        return (1);
    if (why == REASON_RUNS)
        memcpy(before_private + to, before_own + from, len);
    if (memcmp(before_shared, e->shared, PAGE) != 0
        || memcmp(before_private, e->private, PAGE) != 0
        || memcmp(before_own, e->own, PAGE) != 0)
        return (memo_say("seed %llu: acc_copy_to_private to %u of %u bytes "
            "gave other bytes than the copy\n", (unsigned long long)e->seed, to,
            len), 1);
    e->reach[CALL_COPY][why]++;
    e->reach[CALL_COPY][REASON_LOW_EDGE] += why == REASON_RUNS
        && to == m->scratch;
    e->reach[CALL_COPY][REASON_HIGH_EDGE] += why == REASON_RUNS
        && to + len == m->published;
    return (0);
}

static int check_more(seed_t *e)
{
    more_t m;
    uint32_t k;
    int bad = 0;

    write_more(e, &m);
    for (uint32_t n = 0; n < MORE_CALLS && !bad; n++) {
        k = pick(&e->s, 3);
        bad = k == 0 ? check_location(e, &m) : k == 1 ? check_rows(e)
            : check_copy(e, &m);
    }
    return (bad);
}

static int check_seed(world_t *w, uint64_t seed,
    uint32_t (*reach)[REASON_COUNT])
{
    seed_t e = { .w = w, .seed = seed, .acc_reach = reach[CALL_ACC],
        .column_reach = reach[CALL_COLUMN], .extra_reach = reach[CALL_OTHER],
        .reach = reach };
    uint32_t kind;
    int bad = 0;

    e.s = seed * 2654435761u + 0x9E3779B97F4A7C15u;
    e.shared = wasmtime_memory_data(w->ctx, &w->mem[0]);
    e.private = wasmtime_memory_data(w->ctx, &w->mem[1]);
    e.own = wasmtime_memory_data(w->ctx, &w->mem[2]);
    make_layout(&e.l, &e.s);
    write_layout(&e.l, e.private, e.shared, &e.s);
    for (uint32_t i = 0; i < PAGE; i++)
        e.own[i] = (uint8_t)next(&e.s);
    for (uint32_t n = 0; n < CALLS && !bad; n++) {
        if (n == CALLS - CALLS / 4) {
            e.l.grants_on = 0;
            put32(e.private, 128, 0);
        }
        kind = pick(&e.s, 10);
        if (kind < 4)
            bad = check_column(&e);
        else
            bad = kind < 7 ? check_acc(&e) : check_extra(&e);
    }
    if (!bad)
        bad = check_more(&e);
    return (bad);
}

/* Gives the code that a trap gave bridge.fail, or UINT32_MAX for a trap with none. */
static uint32_t order_trap(world_t *w, wasmtime_error_t *error,
    wasm_trap_t *trap)
{
    if (error)
        wasmtime_error_delete(error);
    if (trap)
        wasm_trap_delete(trap);
    if (!error && !trap)
        return (0);
    return (w->failed ? w->failed : UINT32_MAX);
}

/* Runs a column call of the order rule: its span at SPAN, its values at BUFFER. */
static uint32_t order_column(world_t *w, const twin_order_call_t *c)
{
    uint32_t span[6] = { c->slot, c->table, c->first, c->count, c->field,
        c->width };
    wasmtime_val_t args[2];
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;

    memcpy(wasmtime_memory_data(w->ctx, &w->mem[2]) + SPAN, span,
        sizeof(span));
    args[0].kind = WASMTIME_I32;
    args[0].of.i32 = (int32_t)SPAN;
    args[1].kind = WASMTIME_I32;
    args[1].of.i32 = (int32_t)BUFFER;
    w->failed = 0;
    error = wasmtime_func_call(w->ctx,
        &w->column[c->call == TWIN_ORDER_COLUMN_SET], args, 2, nullptr, 0,
        &trap);
    return (order_trap(w, error, trap));
}

/* Runs a toggle call of the order rule. */
static uint32_t order_toggle(world_t *w, const twin_order_call_t *c)
{
    uint32_t i = (uint32_t)(c->call - TWIN_ORDER_IS_ON);
    wasmtime_val_t args[4];
    wasmtime_val_t result;
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;
    uint32_t values[4] = { c->slot, c->table, c->row, 1 };

    for (uint32_t k = 0; k < 4; k++) {
        args[k].kind = WASMTIME_I32;
        args[k].of.i32 = (int32_t)values[k];
    }
    w->failed = 0;
    error = wasmtime_func_call(w->ctx, &w->toggle[i], args, i == 1 ? 4 : 3,
        &result, i == 1 ? 0 : 1, &trap);
    return (order_trap(w, error, trap));
}

/* Gives whether acc_get_location knows the id. The id 0 is never alive. */
static bool order_alive(world_t *w, uint64_t id)
{
    wasmtime_val_t arg = { .kind = WASMTIME_I64, .of.i64 = (int64_t)id };
    wasmtime_val_t result = { .of.i64 = -1 };
    wasm_trap_t *trap = nullptr;

    return (id != 0 && !order_trap(w, wasmtime_func_call(w->ctx, &w->more[0],
        &arg, 1, &result, 1, &trap), trap) && result.of.i64 != -1);
}

/*
** Runs a has of the order rule, as bridge_has of include/bridge_wasm_kept.h
** does: acc_has answers for each id of a singleton, and for a live id of a
** type with a value for an id.
*/
static uint32_t order_has(world_t *w, const twin_order_call_t *c)
{
    twin_order_world_t o = { .priv = wasmtime_memory_data(w->ctx,
        &w->mem[1]) };
    bool known = c->slot < twin_order_header(&o, offsetof(bridge_header_t,
        types)) && twin_order_get(o.priv, TWIN_ORDER_KINDS + 4u * c->slot)
        != BRIDGE_SINGLETON;
    wasmtime_val_t args[2] = {
        { .kind = WASMTIME_I32, .of.i32 = (int32_t)c->slot },
        { .kind = WASMTIME_I32, .of.i32 = (int32_t)c->row }
    };
    wasmtime_val_t result = { .of.i32 = 0 };
    wasm_trap_t *trap = nullptr;
    uint32_t failed;

    if (known && !order_alive(w, ((uint64_t)c->table << 32) | c->row))
        return (0);
    w->failed = 0;
    failed = order_trap(w, wasmtime_func_call(w->ctx, &w->has, args, 2,
        &result, 1, &trap), trap);
    return (failed ? failed : result.of.i32 ? TWIN_ORDER_TRUE : 0);
}

/*
** Runs a call of the order rule: gives 0 when it passes, or the code of its
** trap, and the answer of a has.
*/
static uint32_t order_run(void *ctx, const twin_order_call_t *c)
{
    world_t *w = ctx;
    uint32_t i = (uint32_t)__builtin_ctz(c->width ? c->width : 1);
    uint64_t out = 0;

    if (c->call == TWIN_ORDER_HAS)
        return (order_has(w, c));
    if (c->call >= TWIN_ORDER_IS_ON)
        return (order_toggle(w, c));
    if (c->call >= TWIN_ORDER_COLUMN_GET)
        return (order_column(w, c));
    if (!call(w, (c->call == TWIN_ORDER_SET ? 4 : 0) + i, c->slot,
            ((uint64_t)c->table << 32) | c->row, c->field, 0, &out))
        return (0);
    return (w->failed ? w->failed : UINT32_MAX);
}

/*
** The order rule on the accessors of the file: the header of each seed in the
** private and the shared memory, and the calls of twin_order.h.
*/
static uint32_t run_order(world_t *w, FILE *f, uint32_t *seeds)
{
    twin_order_world_t o = { .priv = wasmtime_memory_data(w->ctx, &w->mem[1]),
        .shared = wasmtime_memory_data(w->ctx, &w->mem[0]) };
    static twin_order_tally_t tally;
    unsigned long long seed;
    uint32_t fail = 0;

    memset(&tally, 0, sizeof(tally));
    while (fscanf(f, "%llu", &seed) == 1) {
        (*seeds)++;
        fail += (uint32_t)twin_order_seed(&o, seed, order_run, w, &tally);
    }
    fail += twin_order_missed(&tally);
    memo_say("the order of the checks: %u seeds, %u calls, %u fail\n", *seeds,
        tally.calls, fail);
    return (fail);
}

static char *rule_text;
static size_t rule_size;
static const char *rule_seeds;

/* Whether the line is ";; cut <names>" with the name among the names. */
static bool cut_names(const char *line, const char *name)
{
    size_t n = strlen(name);
    const char *at;

    while (*line == ' ')
        line++;
    if (strncmp(line, ";; cut ", 7) || !strncmp(line, ";; cut end", 10))
        return (false);
    at = line + 6;
    while ((at = strstr(at, name)) != nullptr) {
        if (at[-1] == ' ' && (at[n] == ' ' || at[n] == '\n' || at[n] == '\r'))
            return (true);
        at += n;
    }
    return (false);
}

/* Cuts the blocks of the name: keeps only their lines ";;=<name> ". */
static size_t cut_text(char *text, const char *name)
{
    char *out = text;
    char *line = text;
    bool in = false;
    bool found = false;
    size_t n = strlen(name);

    while (*line) {
        char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) + 1 : strlen(line);
        const char *word = line + strspn(line, " ");

        if (!in && cut_names(line, name)) {
            in = true;
            found = true;
        } else if (in && !strncmp(word, ";; cut end", 10))
            in = false;
        else if (!in) {
            memmove(out, line, len);
            out += len;
        } else if (!strncmp(word, ";;=", 3) && !strncmp(word + 3, name, n)
            && word[3 + n] == ' ') {
            len -= (size_t)(word + 4 + n - line);
            memmove(out, word + 4 + n, len);
            out += len;
        }
        line += end ? (size_t)(end - line) + 1 : strlen(line);
    }
    *out = 0;
    return (found ? (size_t)(out - text) : 0);
}

/* Whether each reason of the list was reached. */
static int reached(const char *what, const uint32_t *reach, const char *needs)
{
    char list[512];
    int missed = 0;

    memo_say("reach of the %s calls:", what);
    for (int r = 0; r < REASON_COUNT; r++)
        memo_say(" %s %u", REASONS[r], reach[r]);
    memo_say("\n");
    snprintf(list, sizeof(list), " %s ", needs);
    for (int r = 0; r < REASON_COUNT; r++) {
        char word[32];

        snprintf(word, sizeof(word), " %s ", REASONS[r]);
        if (strstr(list, word) && !reach[r]) {
            memo_say("the seeds did not reach %s of the %s calls\n", REASONS[r],
                what);
            missed = 1;
        }
    }
    return (missed);
}

static int run(int count, char **words)
{
    world_t w;
    unsigned long long seed;
    uint32_t reach[CALL_COUNT][REASON_COUNT] = { };
    int status;
    uint32_t seeds = 0;
    uint32_t fail = 0;
    size_t size = rule_size;
    char *text = malloc(rule_size + 1);
    FILE *f = fopen(rule_seeds, "r");

    bool order = count >= 2 && !strcmp(words[1], "order");

    if (!text || !f || count < 2 || (strcmp(words[1], "rule") && !order)
        || (count != 2 && (count != 4 || strcmp(words[2], "cut")))) {
        memo_say("grants-rules: give rule or order, then cut <name> or "
            "nothing\n");
        free(text);
        return (f && fclose(f), 2);
    }
    if (count == 2 && !order && memo_again(&status)) {
        free(text);
        fclose(f);
        return (status);
    }
    memcpy(text, rule_text, rule_size + 1);
    if (count == 4)
        size = cut_text(text, words[3]);
    if (!size || open_world(&w, text, size)) {
        memo_say("grants-rules: no cut %s, or no world\n", words[count - 1]);
        free(text);
        fclose(f);
        return (count == 2 && !order ? memo_keep(2) : 2);
    }
    free(text);
    while (!order && fscanf(f, "%llu", &seed) == 1) {
        seeds++;
        fail += (uint32_t)check_seed(&w, seed, reach);
    }
    if (order)
        fail = run_order(&w, f, &seeds);
    fclose(f);
    if (!order) {
        for (int k = 0; k < CALL_COUNT; k++)
            fail += (uint32_t)reached(CALL_NAMES[k], reach[k], CALL_NEEDS[k]);
        memo_say("the grants of the accessors: %u seeds, %u fail\n", seeds,
            fail);
    }
    wasmtime_store_delete(w.store);
    wasm_engine_delete(w.engine);
    status = fail != 0;
    return (count == 2 && !order ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    FILE *f = argc == 3 ? fopen(argv[1], "rb") : nullptr;
    long size;
    int status;

    if (!f)
        return (memo_say("usage: grants-rules <acc.wat> <seeds>\n"), 2);
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    rule_text = malloc((size_t)size + 1);
    if (!rule_text || fread(rule_text, 1, (size_t)size, f) != (size_t)size)
        return (fclose(f), free(rule_text), 2);
    fclose(f);
    rule_text[size] = 0;
    rule_size = (size_t)size;
    rule_seeds = argv[2];
    setvbuf(stdout, nullptr, _IONBF, 0);
    status = rows_run(run);
    free(rule_text);
    return (status);
}

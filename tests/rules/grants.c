/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: each accessor call and each column call outside its grant or its
** range traps and writes nothing, and each call inside them runs: a read
** gives the plain read, and a write changes only its cells. Before its trap,
** a call gives bridge.fail the code of include/bridge_check.h of its reason.
** Usage: grants-rules <acc.wat> <seeds>, then 1 row a line on the input:
**   rule          runs the rule on the accessors as the file states them.
**   rule cut <c>  first cuts <c> out of the file, so the rule must fail by its
**                 claim. A block from a line ";; cut <names>" to ";; cut end"
**                 names its cuts. The cut of a name removes the block, but
**                 keeps its lines ";;=<name> ", without that mark.
**   order         runs the order rule of tests/twin/order/twin_order.h on the
**                 accessors, the column calls and the toggle calls: each call
**                 fails the first of its checks that fail. BB-Native runs the
**                 same rule on its header. "order cut <c>" cuts as above.
** Each reason to trap, and each edge of a call that runs, must be reached
** across the seeds, else the rule fails: a cut that the seeds do not reach
** proves nothing. The bytes past each count hold values that pass the checks,
** so a check that a later check masks still fails when it is cut.
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <wasm.h>
#include <wasmtime.h>

#include "memo.h"
#include "rows.h"
#include "twin_order.h"

constexpr uint32_t PAGE = 65536;
constexpr uint32_t CALLS = 400;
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
    REASON_COUNT
};

/*
** The code of include/bridge_check.h that the accessors give bridge.fail for
** each reason, before their trap. A reason that is no trap has none.
*/
static const uint32_t CODES[REASON_COUNT] = {
    [REASON_SLOT] = 1, [REASON_GRANT] = 21, [REASON_WRITE] = 2,
    [REASON_FIELD] = 3, [REASON_WRAP] = 3, [REASON_ONE] = 8, [REASON_KIND] = 5,
    [REASON_TABLE] = 4, [REASON_BASE] = 5, [REASON_ROW] = 6, [REASON_OWN] = 40
};

static const char *const REASONS[REASON_COUNT] = {
    "runs", "slot", "grant", "write", "field", "one", "kind", "table", "base",
    "row", "own", "wrap", "field-edge", "row-edge", "own-edge", "last-slot",
    "last-table", "need", "table-kind", "toggle-kind", "first-field"
};

/* The reasons and edges that the seeds must reach, for each kind of call. */
static const char ACC_NEEDS[] = "runs slot grant write field one table base "
    "row wrap field-edge row-edge first-field";
static const char COLUMN_NEEDS[] = "runs slot grant write field kind table "
    "base row own wrap field-edge row-edge own-edge last-slot last-table need "
    "table-kind toggle-kind first-field";

static const accessor_t ACCESSORS[] = {
    { "acc_get_u8", 1, 0 }, { "acc_get_u16", 2, 0 }, { "acc_get_32", 4, 0 },
    { "acc_get_64", 8, 0 }, { "acc_set_8", 1, 1 }, { "acc_set_16", 2, 1 },
    { "acc_set_32", 4, 1 }, { "acc_set_64", 8, 1 }
};
constexpr uint32_t ACCESSOR_COUNT = sizeof(ACCESSORS) / sizeof(ACCESSORS[0]);

static const char *const TOGGLES[3] = {
    "acc_is_on", "acc_set_toggle", "acc_next_on"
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

static void make_layout(layout_t *l, uint64_t *s)
{
    static const uint32_t strides[] = { 4, 8, 12, 16, 24 };
    static const uint32_t kinds[] = { 1, 3, 5 };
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
        l->kind[k] = kinds[pick(s, 3)];
        if (l->kind[k] == 5 && pick(s, 4) != 0) {
            l->one[k] = at;
            at += l->stride[k];
        }
        for (uint32_t t = 0; t < l->tables && l->kind[k] != 5; t++) {
            if (pick(s, 4) == 0)
                continue;
            l->base[t][k] = at;
            at += l->rows[t] * l->stride[k] + 8;
        }
    }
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

/* The address of a call, or -1 when the call must trap, with its reason. */
static int64_t oracle(const layout_t *l, const accessor_t *a, uint32_t slot,
    uint32_t table, uint32_t row, uint32_t field, enum reason *why)
{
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
    uint32_t failed;
} world_t;

/* The import bridge.fail: keeps the code of the failed check, and traps. */
static wasm_trap_t *fail_import(void *env,
    [[maybe_unused]] wasmtime_caller_t *caller, const wasmtime_val_t *args,
    [[maybe_unused]] size_t nargs, [[maybe_unused]] wasmtime_val_t *results,
    [[maybe_unused]] size_t nresults)
{
    ((world_t *)env)->failed = (uint32_t)args[0].of.i32;
    return (wasmtime_trap_new("bridge.fail", 11));
}

/* Defines the function of the import bridge.fail of the world. */
static void define_fail(world_t *w, wasmtime_extern_t *ext)
{
    wasm_valtype_vec_t params;
    wasm_valtype_vec_t results;
    wasm_functype_t *ty;

    wasm_valtype_vec_new_uninitialized(&params, 1);
    params.data[0] = wasm_valtype_new(WASM_I32);
    wasm_valtype_vec_new_empty(&results);
    ty = wasm_functype_new(&params, &results);
    ext->kind = WASMTIME_EXTERN_FUNC;
    wasmtime_func_new(w->ctx, ty, fail_import, w, nullptr, &ext->of.func);
    wasm_functype_delete(ty);
}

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
    wasm_byte_vec_t bin;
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
    define_fail(w, &imports[3]);
    if (wasmtime_instance_new(w->ctx, module, imports, 4, &w->instance, &trap)
        || trap)
        return (memo_say("grants-rules: no instance\n"), 1);
    wasmtime_module_delete(module);
    for (uint32_t i = 0; i < ACCESSOR_COUNT; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance,
                ACCESSORS[i].name, strlen(ACCESSORS[i].name), &ext))
            return (memo_say("grants-rules: no %s\n", ACCESSORS[i].name), 1);
        w->func[i] = ext.of.func;
    }
    for (uint32_t i = 0; i < 2; i++) {
        const char *name = i ? "acc_column_set" : "acc_column_get";

        if (!wasmtime_instance_export_get(w->ctx, &w->instance, name,
                strlen(name), &ext))
            return (memo_say("grants-rules: no %s\n", name), 1);
        w->column[i] = ext.of.func;
    }
    for (uint32_t i = 0; i < 3; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance, TOGGLES[i],
                strlen(TOGGLES[i]), &ext))
            return (memo_say("grants-rules: no %s\n", TOGGLES[i]), 1);
        w->toggle[i] = ext.of.func;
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
} seed_t;

/* A field near 2^32 in 1 call of 16, so a check that wraps lets it run. */
static uint32_t pick_field(seed_t *e, uint32_t slot)
{
    if (pick(&e->s, 16) == 0)
        return (UINT32_MAX - pick(&e->s, 8));
    return (pick(&e->s, slot < e->l.types ? e->l.stride[slot] + 2 : 26));
}

static int check_acc(seed_t *e)
{
    uint32_t i = pick(&e->s, ACCESSOR_COUNT);
    const accessor_t *a = &ACCESSORS[i];
    uint32_t slot = pick(&e->s, e->l.types + 2);
    uint32_t table = pick(&e->s, e->l.tables + 1);
    uint32_t row = pick(&e->s, 8);
    uint32_t field = pick_field(e, slot);
    uint64_t v = next(&e->s);
    uint64_t got = 0;
    uint64_t want = 0;
    uint64_t mask = a->width == 8 ? ~0ull : (1ull << (8 * a->width)) - 1;
    enum reason why;
    int64_t at = oracle(&e->l, a, slot, table, row, field, &why);
    int trapped;

    memcpy(before_shared, e->shared, PAGE);
    memcpy(before_private, e->private, PAGE);
    trapped = call(e->w, i, slot, ((uint64_t)table << 32) | row, field, v,
        &got);
    if (at < 0 && !trapped)
        return (memo_say("seed %llu: %s slot %u table %u row %u field %u ran "
            "outside its grant or range\n", (unsigned long long)e->seed,
            a->name, slot, table, row, field), 1);
    if (at >= 0 && trapped)
        return (memo_say("seed %llu: %s slot %u table %u row %u field %u "
            "trapped inside its grant\n", (unsigned long long)e->seed,
            a->name, slot, table, row, field), 1);
    if (at < 0 && named(e->w, why, e->seed, a->name))
        return (1);
    e->acc_reach[why]++;
    if (at >= 0 && e->l.kind[slot] != 5) {
        e->acc_reach[REASON_FIELD_EDGE] += field + a->width
            == e->l.stride[slot];
        e->acc_reach[REASON_ROW_EDGE] += row + 1 == e->l.rows[table];
    }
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
    if (at >= 0) {
        count_runs(&e->l, c.slot, c.table, c.store, e->column_reach);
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

static int check_seed(world_t *w, uint64_t seed, uint32_t *acc_reach,
    uint32_t *column_reach)
{
    seed_t e = { .w = w, .seed = seed, .acc_reach = acc_reach,
        .column_reach = column_reach };
    int bad = 0;

    e.s = seed * 2654435761u + 0x9E3779B97F4A7C15u;
    e.shared = wasmtime_memory_data(w->ctx, &w->mem[0]);
    e.private = wasmtime_memory_data(w->ctx, &w->mem[1]);
    e.own = wasmtime_memory_data(w->ctx, &w->mem[2]);
    make_layout(&e.l, &e.s);
    write_layout(&e.l, e.private, e.shared, &e.s);
    for (uint32_t i = 0; i < PAGE; i++)
        e.own[i] = (uint8_t)next(&e.s);
    for (uint32_t n = 0; n < CALLS && !bad; n++)
        bad = pick(&e.s, 2) ? check_column(&e) : check_acc(&e);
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

/* Runs a call of the order rule: gives 0 when it passes, or the code of its trap. */
static uint32_t order_run(void *ctx, const twin_order_call_t *c)
{
    world_t *w = ctx;
    uint32_t i = (uint32_t)__builtin_ctz(c->width ? c->width : 1);
    uint64_t out = 0;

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
    char list[256];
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
    uint32_t acc_reach[REASON_COUNT] = { };
    uint32_t column_reach[REASON_COUNT] = { };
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
        fail += (uint32_t)check_seed(&w, seed, acc_reach, column_reach);
    }
    if (order)
        fail = run_order(&w, f, &seeds);
    fclose(f);
    if (!order) {
        fail += (uint32_t)reached("accessor", acc_reach, ACC_NEEDS);
        fail += (uint32_t)reached("column", column_reach, COLUMN_NEEDS);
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

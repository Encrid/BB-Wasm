/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: each call by id to a sparse set or a direct-indexed type reaches the
** cell of the id, and traps for an id that the type lacks; acc_has tells the
** same presence; acc_get_entity gives the id of each row; acc_is_on gives the
** bit of the row, and acc_set_toggle sets that bit and keeps the count of the
** rows on. Each call that must trap writes nothing.
** Usage: storage-rules <acc.wat> <seeds>, then 1 row a line on the input:
**   rule          runs the rule on the accessors as the file states them.
**   rule cut <c>  first cuts <c> out of the file, as tests/rules/grants.c
**                 does, so the rule must fail by its claim.
** For each seed, a layout of entities, tables and types of each storage, then
** seeded calls. Each kind of call, each reason to trap and each edge must be
** reached across the seeds, else the rule fails.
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

constexpr uint32_t PAGE = 65536;
constexpr uint32_t CALLS = 400;
constexpr uint32_t MAX_TYPES = 8;
constexpr uint32_t MAX_TABLES = 3;
constexpr uint32_t MAX_ROWS = 80;
constexpr uint32_t MAX_ENTITIES = 130;
constexpr uint32_t STRIDES = 512;
constexpr uint32_t WRITABLE = 576;
constexpr uint32_t KINDS = 640;
constexpr uint32_t ONES = 704;
constexpr uint32_t BASES = 1024;
constexpr uint32_t BLOCKS = 32;
constexpr uint32_t ENTRIES = 64;
constexpr uint32_t DATA = 2048;

enum kind : uint8_t {
    KIND_TABLE = 1,
    KIND_SPARSE = 2,
    KIND_TOGGLE = 3,
    KIND_DIRECT = 4,
    KIND_ONE = 5
};

enum reach : uint8_t {
    REACH_SPARSE = 0,
    REACH_DIRECT,
    REACH_SPARSE_LACKS,
    REACH_DIRECT_LACKS,
    REACH_ID_ZERO,
    REACH_INDEX,
    REACH_GENERATION,
    REACH_FIELD,
    REACH_WRITE,
    REACH_HAS,
    REACH_HAS_NOT,
    REACH_ENTITY,
    REACH_ENTITY_LATER,
    REACH_ENTITY_PAST,
    REACH_ON,
    REACH_OFF,
    REACH_OTHER_BIT,
    REACH_TOGGLE_PAST,
    REACH_TURN_ON,
    REACH_TURN_OFF,
    REACH_SAME,
    REACH_READ_ONLY,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "sparse", "direct", "sparse-lacks", "direct-lacks", "id-zero", "index",
    "generation", "field", "write", "has", "has-not", "entity",
    "entity-later", "entity-past", "on", "off", "other-bit", "toggle-past",
    "turn-on", "turn-off", "same", "read-only"
};

typedef struct {
    uint32_t types;
    uint32_t tables;
    uint32_t entities;
    uint32_t rows[MAX_TABLES];
    uint32_t generation[MAX_ENTITIES];
    uint32_t kind[MAX_TYPES];
    uint32_t stride[MAX_TYPES];
    uint32_t writable[MAX_TYPES];
    uint32_t one[MAX_TYPES];
    uint32_t base[MAX_TABLES][MAX_TYPES];
    uint32_t block[MAX_TABLES];
} layout_t;

enum call_name : uint8_t {
    CALL_GET_32 = 0,
    CALL_GET_64,
    CALL_SET_32,
    CALL_SET_64,
    CALL_HAS,
    CALL_ENTITY,
    CALL_IS_ON,
    CALL_SET_TOGGLE,
    CALL_COUNT
};

static const char *const CALL_NAMES[CALL_COUNT] = {
    "acc_get_32", "acc_get_64", "acc_set_32", "acc_set_64", "acc_has",
    "acc_get_entity", "acc_is_on", "acc_set_toggle"
};

typedef struct {
    wasm_engine_t *engine;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_memory_t mem[3];
    wasmtime_instance_t instance;
    wasmtime_func_t func[CALL_COUNT];
    uint32_t failed;
} world_t;

typedef struct {
    world_t *w;
    layout_t l;
    uint64_t s;
    uint64_t seed;
    uint8_t *shared;
    uint8_t *private;
    uint32_t *reach;
} seed_t;

static uint8_t want_shared[PAGE];
static uint8_t want_private[PAGE];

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

static uint32_t get32(const uint8_t *m, uint32_t at)
{
    uint32_t v;

    memcpy(&v, m + at, 4);
    return (v);
}

static uint64_t get64(const uint8_t *m, uint32_t at)
{
    uint64_t v;

    memcpy(&v, m + at, 8);
    return (v);
}

/* The bit of the index in the words of bits at the offset. */
static uint32_t bit_of(const uint8_t *m, uint32_t bits, uint32_t i)
{
    return ((uint32_t)(get64(m, bits + (i >> 6) * 8) >> (i & 63)) & 1);
}

static void set_bit(uint8_t *m, uint32_t bits, uint32_t i, uint32_t on)
{
    uint64_t word = get64(m, bits + (i >> 6) * 8);

    word = (word & ~(1ull << (i & 63))) | ((uint64_t)on << (i & 63));
    memcpy(m + bits + (i >> 6) * 8, &word, 8);
}

static uint32_t take(uint32_t *at, uint32_t size)
{
    uint32_t got = *at;

    *at = (*at + size + 7) & ~7u;
    return (got);
}

/* Bits for count rows, after a head of 16 bytes: bits at -16, count at -12. */
static uint32_t make_bits(seed_t *e, uint32_t *at, uint32_t count,
    uint32_t data)
{
    uint32_t base = take(at, 16 + data) + 16;
    uint32_t bits = take(at, ((count + 63) / 64) * 8);
    uint32_t on = 0;

    put32(e->shared, base - 16, bits);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t b = pick(&e->s, 2);

        set_bit(e->shared, bits, i, b);
        on += b;
    }
    put32(e->shared, base - 12, on);
    return (base);
}

static void make_slot(seed_t *e, uint32_t k, uint32_t *at)
{
    static const uint32_t strides[] = { 4, 8, 12, 16 };
    layout_t *l = &e->l;
    uint32_t cells;

    l->stride[k] = strides[pick(&e->s, 4)];
    if (l->kind[k] == KIND_SPARSE) {
        cells = take(at, l->entities * 4);
        l->one[k] = cells;
        for (uint32_t i = 0; i < l->entities; i++)
            put32(e->shared, cells + 4 * i, pick(&e->s, 2)
                ? take(at, l->stride[k]) : 0);
    }
    if (l->kind[k] == KIND_DIRECT)
        l->one[k] = make_bits(e, at, l->entities,
            l->entities * l->stride[k]);
    if (l->kind[k] == KIND_ONE && pick(&e->s, 2))
        l->one[k] = take(at, l->stride[k]);
    for (uint32_t t = 0; t < l->tables; t++) {
        if ((l->kind[k] != KIND_TABLE && l->kind[k] != KIND_TOGGLE)
            || pick(&e->s, 4) == 0)
            continue;
        l->base[t][k] = l->kind[k] == KIND_TOGGLE ? make_bits(e, at,
            l->rows[t], l->rows[t] * l->stride[k])
            : take(at, l->rows[t] * l->stride[k] + 8);
    }
}

/*
** The first 4 slots: a sparse set and a direct-indexed type, 1 of the 2 read
** only by the seed, a toggle, and a toggle that is read only. Then a kind
** from the seed. The bytes of the cells hold values from the seed.
*/
static void make_layout(seed_t *e)
{
    static const uint32_t first[4] = { KIND_SPARSE, KIND_TOGGLE, KIND_DIRECT,
        KIND_TOGGLE };
    layout_t *l = &e->l;
    uint32_t at = DATA;

    memset(l, 0, sizeof(*l));
    memset(e->shared, 0, DATA);
    for (uint32_t i = DATA; i < PAGE; i++)
        e->shared[i] = (uint8_t)next(&e->s);
    l->types = 4 + pick(&e->s, MAX_TYPES - 3);
    l->tables = 1 + pick(&e->s, MAX_TABLES);
    l->entities = 1 + pick(&e->s, MAX_ENTITIES);
    for (uint32_t i = 0; i < l->entities; i++)
        l->generation[i] = 1 + pick(&e->s, 4);
    for (uint32_t t = 0; t < l->tables; t++) {
        l->rows[t] = pick(&e->s, MAX_ROWS + 1);
        l->block[t] = take(&at, l->rows[t] * 8);
        for (uint32_t r = 0; r < l->rows[t]; r++) {
            uint64_t id = next(&e->s);

            memcpy(e->shared + l->block[t] + 8 * r, &id, 8);
        }
    }
    for (uint32_t k = 0; k < l->types; k++) {
        l->kind[k] = k < 4 ? first[k] : 1 + pick(&e->s, 5);
        l->writable[k] = k == 1 || (k >= 4 && pick(&e->s, 4) != 0);
        make_slot(e, k, &at);
    }
    l->writable[e->seed % 2 ? 0 : 2] = 1;
}

static void write_layout(seed_t *e)
{
    const layout_t *l = &e->l;
    uint8_t *p = e->private;

    memset(p, 0, PAGE);
    put32(p, 36, BASES);
    put32(p, 40, l->types);
    put32(p, 44, l->tables);
    put32(p, 48, ENTRIES);
    put32(p, 52, l->entities);
    put32(p, 80, ONES);
    put32(p, 84, 0);
    put32(p, 88, BLOCKS);
    put32(p, 92, STRIDES);
    put32(p, 96, WRITABLE);
    put32(p, 100, KINDS);
    for (uint32_t k = 0; k < MAX_TYPES + 2; k++) {
        put32(p, STRIDES + 4 * k, k < l->types ? l->stride[k] : 16);
        put32(p, WRITABLE + 4 * k, k < l->types ? l->writable[k] : 1);
        put32(p, KINDS + 4 * k, k < l->types ? l->kind[k] : KIND_TOGGLE);
        put32(p, ONES + 4 * k, k < l->types ? l->one[k] : 0);
        for (uint32_t t = 0; t < l->tables && k < l->types; t++)
            put32(p, BASES + 4 * (t * l->types + k), l->base[t][k]);
    }
    for (uint32_t t = 0; t < l->tables; t++) {
        put32(e->shared, 4 * t, l->rows[t]);
        put32(e->shared, BLOCKS + 4 * t, l->block[t]);
    }
    for (uint32_t i = 0; i < l->entities; i++)
        put32(e->shared, ENTRIES + 12 * i + 8, l->generation[i]);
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
        return (wasmtime_error_delete(error),
            memo_say("storage-rules: bad text\n"), 1);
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
            return (wasm_memorytype_delete(type), 1);
        imports[i].kind = WASMTIME_EXTERN_MEMORY;
        imports[i].of.memory = w->mem[i];
    }
    wasm_memorytype_delete(type);
    define_fail(w->ctx, &w->failed, &imports[3]);
    if (wasmtime_instance_new(w->ctx, module, imports, 4, &w->instance, &trap)
        || trap)
        return (memo_say("storage-rules: no instance\n"), 1);
    wasmtime_module_delete(module);
    for (uint32_t i = 0; i < CALL_COUNT; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance,
                CALL_NAMES[i], strlen(CALL_NAMES[i]), &ext))
            return (memo_say("storage-rules: no %s\n", CALL_NAMES[i]), 1);
        w->func[i] = ext.of.func;
        wasmtime_extern_delete(&ext);
    }
    return (0);
}

static wasmtime_val_t i32_of(uint32_t v)
{
    return ((wasmtime_val_t){ .kind = WASMTIME_I32, .of.i32 = (int32_t)v });
}

static wasmtime_val_t i64_of(uint64_t v)
{
    return ((wasmtime_val_t){ .kind = WASMTIME_I64, .of.i64 = (int64_t)v });
}

/* Returns 1 when the call trapped, else its result in out. */
static int call(seed_t *e, uint32_t f, const wasmtime_val_t *args,
    size_t count, uint64_t *out)
{
    static const uint8_t results[CALL_COUNT] = { 1, 1, 0, 0, 1, 1, 1, 0 };
    wasmtime_val_t result = { };
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;

    memcpy(want_shared, e->shared, PAGE);
    memcpy(want_private, e->private, PAGE);
    error = wasmtime_func_call(e->w->ctx, &e->w->func[f], args, count,
        &result, results[f], &trap);
    if (error)
        wasmtime_error_delete(error);
    if (trap)
        wasm_trap_delete(trap);
    if (error || trap)
        return (1);
    *out = result.kind == WASMTIME_I64 ? (uint64_t)result.of.i64
        : (uint64_t)(uint32_t)result.of.i32;
    return (0);
}

/* After the effect of the call is in want_shared: the memory must agree. */
static int agreed(const seed_t *e, const char *name)
{
    if (!memcmp(want_shared, e->shared, PAGE)
        && !memcmp(want_private, e->private, PAGE))
        return (0);
    return (memo_say("seed %llu: %s changed memory other than its cells\n",
        (unsigned long long)e->seed, name), 1);
}

typedef struct {
    bool runs;
    int trapped;
    uint64_t got;
    uint64_t want;
    uint64_t mask;
} verdict_t;

static int judged(const seed_t *e, const char *name, verdict_t v)
{
    if (!v.runs && !v.trapped)
        return (memo_say("seed %llu: %s ran where it must trap\n",
            (unsigned long long)e->seed, name), 1);
    if (v.runs && v.trapped)
        return (memo_say("seed %llu: %s trapped where it must run\n",
            (unsigned long long)e->seed, name), 1);
    if (v.runs && (v.got & v.mask) != (v.want & v.mask))
        return (memo_say("seed %llu: %s gave %llx, the model gives %llx\n",
            (unsigned long long)e->seed, name,
            (unsigned long long)(v.got & v.mask),
            (unsigned long long)(v.want & v.mask)), 1);
    return (agreed(e, name));
}

/* An id: 0, an index past the entities, a stale generation, or a live id. */
static uint64_t pick_id(seed_t *e)
{
    uint32_t way = pick(&e->s, 8);
    uint32_t i = pick(&e->s, e->l.entities);

    if (way == 0)
        return (0);
    if (way == 1)
        return ((uint64_t)(1 + pick(&e->s, 4)) << 32 | (e->l.entities
            + pick(&e->s, 4)));
    if (way == 2)
        return ((uint64_t)(e->l.generation[i] + 1 + pick(&e->s, 3)) << 32 | i);
    return ((uint64_t)e->l.generation[i] << 32 | i);
}

/* The offset that a call by id reaches, or -1 with its reason to trap. */
static int64_t by_id(const seed_t *e, uint32_t k, uint64_t id, uint32_t field,
    uint32_t width, uint32_t store, enum reach *why)
{
    const layout_t *l = &e->l;
    uint32_t i = (uint32_t)id;
    uint32_t cell;

    *why = REACH_WRITE;
    if (store && !l->writable[k])
        return (-1);
    *why = REACH_FIELD;
    if ((uint64_t)field + width > l->stride[k])
        return (-1);
    *why = REACH_ID_ZERO;
    if (id == 0)
        return (-1);
    *why = REACH_INDEX;
    if (i >= l->entities)
        return (-1);
    *why = REACH_GENERATION;
    if ((uint32_t)(id >> 32) != l->generation[i])
        return (-1);
    if (l->kind[k] == KIND_SPARSE) {
        cell = get32(want_shared, l->one[k] + 4 * i);
        *why = cell ? REACH_SPARSE : REACH_SPARSE_LACKS;
        return (cell ? (int64_t)cell + field : -1);
    }
    *why = bit_of(want_shared, get32(want_shared, l->one[k] - 16), i)
        ? REACH_DIRECT : REACH_DIRECT_LACKS;
    if (*why == REACH_DIRECT_LACKS)
        return (-1);
    return ((int64_t)l->one[k] + (int64_t)i * l->stride[k] + field);
}

/* A sparse set or a direct-indexed slot: the first ones, or a later one. */
static uint32_t pick_by_id_slot(seed_t *e)
{
    uint32_t k = pick(&e->s, 2) ? 0 : 2;

    for (uint32_t s = 4; s < e->l.types && pick(&e->s, 2); s++)
        if (e->l.kind[s] == KIND_SPARSE || e->l.kind[s] == KIND_DIRECT)
            k = s;
    return (k);
}

/* A field inside the stride in 3 calls of 4, else up to the stride. */
static uint32_t pick_field(seed_t *e, uint32_t stride, uint32_t width)
{
    if (stride < width || pick(&e->s, 4) == 0)
        return (pick(&e->s, stride + 1));
    return (pick(&e->s, stride - width + 1));
}

static int check_by_id(seed_t *e)
{
    static const uint32_t widths[4] = { 4, 8, 4, 8 };
    uint32_t f = pick(&e->s, 4);
    uint32_t store = f >= CALL_SET_32;
    uint32_t k = pick_by_id_slot(e);
    uint64_t id = pick_id(e);
    uint32_t field = pick_field(e, e->l.stride[k], widths[f]);
    uint64_t v = next(&e->s);
    wasmtime_val_t args[4] = { i32_of(k), i64_of(id), i32_of(field),
        widths[f] == 8 ? i64_of(v) : i32_of((uint32_t)v) };
    verdict_t verdict = { .mask = widths[f] == 8 ? UINT64_MAX : UINT32_MAX };
    enum reach why;
    int64_t at;

    verdict.trapped = call(e, f, args, store ? 4 : 3, &verdict.got);
    at = by_id(e, k, id, field, widths[f], store, &why);
    e->reach[why]++;
    verdict.runs = at >= 0;
    if (verdict.runs && store)
        memcpy(want_shared + at, &v, widths[f]);
    if (verdict.runs && !store)
        memcpy(&verdict.want, want_shared + at, widths[f]);
    if (store)
        verdict.mask = 0;
    return (judged(e, CALL_NAMES[f], verdict));
}

static int check_has(seed_t *e)
{
    const layout_t *l = &e->l;
    uint32_t k = pick(&e->s, l->types + 1);
    uint32_t i = pick(&e->s, l->entities + 2);
    verdict_t v = { .runs = true, .mask = UINT32_MAX };

    v.trapped = call(e, CALL_HAS, (wasmtime_val_t[2]){ i32_of(k),
        i32_of(i) }, 2, &v.got);
    if (k < l->types && l->kind[k] == KIND_ONE)
        v.want = l->one[k] != 0;
    else if (k < l->types && i < l->entities && l->kind[k] == KIND_SPARSE)
        v.want = get32(want_shared, l->one[k] + 4 * i) != 0;
    else if (k < l->types && i < l->entities && l->kind[k] == KIND_DIRECT)
        v.want = bit_of(want_shared, get32(want_shared, l->one[k] - 16), i);
    e->reach[v.want ? REACH_HAS : REACH_HAS_NOT]++;
    return (judged(e, "acc_has", v));
}

static int check_entity(seed_t *e)
{
    const layout_t *l = &e->l;
    uint32_t t = pick(&e->s, l->tables + 1);
    uint32_t r = pick(&e->s, (t < l->tables ? l->rows[t] : 4) + 2);
    verdict_t v = { .runs = t < l->tables && r < l->rows[t],
        .mask = UINT64_MAX };

    v.trapped = call(e, CALL_ENTITY, (wasmtime_val_t[2]){ i32_of(t),
        i32_of(r) }, 2, &v.got);
    if (v.runs)
        v.want = get64(want_shared, l->block[t] + 8 * r);
    e->reach[!v.runs ? REACH_ENTITY_PAST : r ? REACH_ENTITY_LATER
        : REACH_ENTITY]++;
    return (judged(e, "acc_get_entity", v));
}

/* The base of the toggle of the slot in the table, or 0 when a call traps. */
static uint32_t toggle_base(const layout_t *l, uint32_t k, uint32_t t,
    uint32_t r)
{
    if (k >= l->types || l->kind[k] != KIND_TOGGLE || t >= l->tables
        || r >= l->rows[t])
        return (0);
    return (l->base[t][k]);
}

/* A slot of a toggle in 3 calls of 4, else any slot. */
static void aim_toggle(seed_t *e, uint32_t *k, uint32_t *t, uint32_t *r)
{
    *k = pick(&e->s, e->l.types + 1);
    *t = pick(&e->s, e->l.tables + 1);
    if (pick(&e->s, 4)) {
        *k = 1;
        for (uint32_t s = 3; s < e->l.types && pick(&e->s, 2); s++)
            *k = e->l.kind[s] == KIND_TOGGLE ? s : *k;
        *t = pick(&e->s, e->l.tables);
    }
    *r = pick(&e->s, (*t < e->l.tables ? e->l.rows[*t] : 4) + 1);
}

static int check_is_on(seed_t *e)
{
    uint32_t k;
    uint32_t t;
    uint32_t r;
    uint32_t bits;
    verdict_t v = { .mask = UINT32_MAX };
    uint32_t base;

    aim_toggle(e, &k, &t, &r);
    base = toggle_base(&e->l, k, t, r);
    v.runs = base != 0;
    v.trapped = call(e, CALL_IS_ON, (wasmtime_val_t[3]){ i32_of(k),
        i32_of(t), i32_of(r) }, 3, &v.got);
    if (v.runs) {
        bits = get32(want_shared, base - 16);
        v.want = bit_of(want_shared, bits, r);
        e->reach[v.want ? REACH_ON : REACH_OFF]++;
        e->reach[REACH_OTHER_BIT] += v.want
            != bit_of(want_shared, bits, r & ~63u);
    }
    e->reach[REACH_TOGGLE_PAST] += !v.runs;
    return (judged(e, "acc_is_on", v));
}

static int check_set_toggle(seed_t *e)
{
    uint32_t k;
    uint32_t t;
    uint32_t r;
    uint32_t on = pick(&e->s, 3);
    uint32_t base;
    uint32_t bits;
    uint32_t was;
    verdict_t v = { };

    aim_toggle(e, &k, &t, &r);
    base = k < e->l.types && !e->l.writable[k] ? 0 : toggle_base(&e->l, k, t,
        r);
    v.runs = base != 0;
    v.trapped = call(e, CALL_SET_TOGGLE, (wasmtime_val_t[4]){ i32_of(k),
        i32_of(t), i32_of(r), i32_of(on) }, 4, &v.got);
    e->reach[REACH_READ_ONLY] += k < e->l.types && e->l.kind[k] == KIND_TOGGLE
        && !e->l.writable[k];
    e->reach[REACH_TOGGLE_PAST] += !base;
    if (base) {
        bits = get32(want_shared, base - 16);
        was = bit_of(want_shared, bits, r);
        e->reach[was == (on != 0) ? REACH_SAME : on ? REACH_TURN_ON
            : REACH_TURN_OFF]++;
        set_bit(want_shared, bits, r, on != 0);
        put32(want_shared, base - 12, get32(want_shared, base - 12)
            + (on != 0) - was);
    }
    return (judged(e, "acc_set_toggle", v));
}

static int check_seed(world_t *w, uint64_t seed, uint32_t *reach)
{
    seed_t e = { .w = w, .seed = seed, .reach = reach };
    int bad = 0;

    e.s = seed * 2654435761u + 0x9E3779B97F4A7C15u;
    e.shared = wasmtime_memory_data(w->ctx, &w->mem[0]);
    e.private = wasmtime_memory_data(w->ctx, &w->mem[1]);
    make_layout(&e);
    write_layout(&e);
    for (uint32_t n = 0; n < CALLS && !bad; n++) {
        uint32_t c = pick(&e.s, 5);

        bad = c == 0 ? check_by_id(&e) : c == 1 ? check_has(&e)
            : c == 2 ? check_entity(&e) : c == 3 ? check_is_on(&e)
            : check_set_toggle(&e);
    }
    return (bad);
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

static int reached(const uint32_t *reach)
{
    int missed = 0;

    memo_say("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        memo_say(" %s %u", REACH_NAMES[r], reach[r]);
    memo_say("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            memo_say("the seeds did not reach %s\n", REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static int run(int count, char **words)
{
    world_t w;
    unsigned long long seed;
    uint32_t reach[REACH_COUNT] = { };
    int status;
    uint32_t seeds = 0;
    uint32_t fail = 0;
    size_t size = rule_size;
    char *text = malloc(rule_size + 1);
    FILE *f = fopen(rule_seeds, "r");

    if (!text || !f || count < 2 || strcmp(words[1], "rule")
        || (count != 2 && (count != 4 || strcmp(words[2], "cut")))) {
        memo_say("storage-rules: give rule, or rule cut <name>\n");
        free(text);
        return (f && fclose(f), 2);
    }
    if (count == 2 && memo_again(&status)) {
        free(text);
        fclose(f);
        return (status);
    }
    memcpy(text, rule_text, rule_size + 1);
    if (count == 4)
        size = cut_text(text, words[3]);
    if (!size || open_world(&w, text, size)) {
        memo_say("storage-rules: no cut %s, or no world\n", words[count - 1]);
        free(text);
        fclose(f);
        return (count == 2 ? memo_keep(2) : 2);
    }
    free(text);
    while (fscanf(f, "%llu", &seed) == 1) {
        seeds++;
        fail += (uint32_t)check_seed(&w, seed, reach);
    }
    fclose(f);
    fail += (uint32_t)reached(reach);
    memo_say("the storage of the accessors: %u seeds, %u fail\n", seeds,
        fail);
    wasmtime_store_delete(w.store);
    wasm_engine_delete(w.engine);
    status = fail != 0;
    return (count == 2 ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    FILE *f = argc == 3 ? fopen(argv[1], "rb") : nullptr;
    long size;
    int status;

    if (!f)
        return (memo_say("usage: storage-rules <acc.wat> <seeds>\n"), 2);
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

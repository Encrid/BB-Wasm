/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: each accessor call outside its grant or its range traps and writes
** nothing, and each call inside them runs and gives the plain read.
** Usage: grants-rules <acc.wat> <seeds> [mutant]
** The mutant writes a full grant into the module, but the oracle keeps the
** grants of the seed. Thus calls outside the grant run, and the rule fails.
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <wasm.h>
#include <wasmtime.h>

constexpr uint32_t PAGE = 65536;
constexpr uint32_t CALLS = 400;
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

static const accessor_t ACCESSORS[] = {
    { "acc_get_u8", 1, 0 }, { "acc_get_u16", 2, 0 }, { "acc_get_32", 4, 0 },
    { "acc_get_64", 8, 0 }, { "acc_set_8", 1, 1 }, { "acc_set_16", 2, 1 },
    { "acc_set_32", 4, 1 }, { "acc_set_64", 8, 1 }
};
constexpr uint32_t ACCESSOR_COUNT = sizeof(ACCESSORS) / sizeof(ACCESSORS[0]);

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
    uint64_t *s, int mutant)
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
        private[GRANTS + k] = mutant ? 2 : l->level[k];
        put32(private, STRIDES + 4 * k, l->stride[k]);
        put32(private, WRITABLE + 4 * k, l->writable[k]);
        put32(private, KINDS + 4 * k, l->kind[k]);
        put32(private, ONES + 4 * k, l->one[k]);
        for (uint32_t t = 0; t < l->tables; t++)
            put32(private, BASES + 4 * (t * l->types + k), l->base[t][k]);
    }
    for (uint32_t i = DATA; i < PAGE; i++)
        shared[i] = (uint8_t)next(s);
    memset(shared, 0, DATA);
    for (uint32_t t = 0; t < l->tables; t++)
        put32(shared, 4 * t, l->rows[t]);
}

/* The address of a call, or -1 when the call must trap. */
static int64_t oracle(const layout_t *l, const accessor_t *a, uint32_t slot,
    uint32_t table, uint32_t row, uint32_t field)
{
    uint32_t base;

    if (slot >= l->types)
        return (-1);
    if (l->grants_on && l->level[slot] < 1 + a->store)
        return (-1);
    if (a->store && !l->writable[slot])
        return (-1);
    if ((uint64_t)field + a->width > l->stride[slot])
        return (-1);
    if (l->kind[slot] == 5)
        return (l->one[slot] ? (int64_t)l->one[slot] + field : -1);
    if (table >= l->tables)
        return (-1);
    base = l->base[table][slot];
    if (base == 0 || row >= l->rows[table])
        return (-1);
    return ((int64_t)base + (int64_t)row * l->stride[slot] + field);
}

typedef struct {
    wasm_engine_t *engine;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_memory_t mem[3];
    wasmtime_instance_t instance;
    wasmtime_func_t func[ACCESSOR_COUNT];
} world_t;

static int open_world(world_t *w, const char *path)
{
    wasm_byte_vec_t bin;
    wasmtime_module_t *module = nullptr;
    wasmtime_extern_t imports[3];
    wasmtime_extern_t ext;
    wasm_trap_t *trap = nullptr;
    wasm_limits_t limits = { 1, 1 };
    wasm_memorytype_t *type;
    char *text;
    long size;
    FILE *f = fopen(path, "rb");

    if (f == nullptr)
        return (fprintf(stderr, "grants-rules: cannot open %s\n", path), 1);
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    text = malloc((size_t)size);
    if (text == nullptr || fread(text, 1, (size_t)size, f) != (size_t)size)
        return (fclose(f), free(text), 1);
    fclose(f);
    if (wasmtime_wat2wasm(text, (size_t)size, &bin) != nullptr)
        return (free(text), fprintf(stderr, "grants-rules: bad text\n"), 1);
    free(text);
    w->engine = wasm_engine_new();
    w->store = wasmtime_store_new(w->engine, nullptr, nullptr);
    w->ctx = wasmtime_store_context(w->store);
    if (wasmtime_module_new(w->engine, (uint8_t *)bin.data, bin.size, &module))
        return (wasm_byte_vec_delete(&bin), 1);
    wasm_byte_vec_delete(&bin);
    type = wasm_memorytype_new(&limits);
    for (int i = 0; i < 3; i++) {
        if (wasmtime_memory_new(w->ctx, type, &w->mem[i]))
            return (1);
        imports[i].kind = WASMTIME_EXTERN_MEMORY;
        imports[i].of.memory = w->mem[i];
    }
    wasm_memorytype_delete(type);
    if (wasmtime_instance_new(w->ctx, module, imports, 3, &w->instance, &trap)
        || trap)
        return (fprintf(stderr, "grants-rules: no instance\n"), 1);
    wasmtime_module_delete(module);
    for (uint32_t i = 0; i < ACCESSOR_COUNT; i++) {
        if (!wasmtime_instance_export_get(w->ctx, &w->instance,
                ACCESSORS[i].name, strlen(ACCESSORS[i].name), &ext))
            return (fprintf(stderr, "grants-rules: no %s\n", ACCESSORS[i].name), 1);
        w->func[i] = ext.of.func;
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

static int check_seed(world_t *w, uint64_t seed, int mutant)
{
    layout_t l;
    uint64_t s = seed * 2654435761u + 0x9E3779B97F4A7C15u;
    uint8_t *shared = wasmtime_memory_data(w->ctx, &w->mem[0]);
    uint8_t *private = wasmtime_memory_data(w->ctx, &w->mem[1]);

    make_layout(&l, &s);
    write_layout(&l, private, shared, &s, mutant);
    for (uint32_t n = 0; n < CALLS; n++) {
        uint32_t i = pick(&s, ACCESSOR_COUNT);
        const accessor_t *a = &ACCESSORS[i];
        uint32_t slot = pick(&s, l.types + 2);
        uint32_t table = pick(&s, l.tables + 1);
        uint32_t row = pick(&s, 8);
        uint32_t field = pick(&s, slot < l.types ? l.stride[slot] + 2 : 26);
        uint64_t v = next(&s);
        uint64_t got = 0;
        uint64_t want = 0;
        uint64_t mask = a->width == 8 ? ~0ull : (1ull << (8 * a->width)) - 1;
        int64_t at = oracle(&l, a, slot, table, row, field);
        int trapped;

        memcpy(before_shared, shared, PAGE);
        memcpy(before_private, private, PAGE);
        trapped = call(w, i, slot, ((uint64_t)table << 32) | row, field, v, &got);
        if (at < 0 && !trapped)
            return (printf("seed %llu: %s slot %u table %u row %u field %u ran outside its grant or range\n",
                (unsigned long long)seed, a->name, slot, table, row, field), 1);
        if (at >= 0 && trapped)
            return (printf("seed %llu: %s slot %u table %u row %u field %u trapped inside its grant\n",
                (unsigned long long)seed, a->name, slot, table, row, field), 1);
        if (at >= 0 && a->store)
            memcpy(before_shared + at, &v, a->width);
        if (at >= 0 && !a->store) {
            memcpy(&want, before_shared + at, a->width);
            if ((got & mask) != (want & mask))
                return (printf("seed %llu: %s gave %llx, the plain read is %llx\n",
                    (unsigned long long)seed, a->name, (unsigned long long)got,
                    (unsigned long long)want), 1);
        }
        if (memcmp(before_shared, shared, PAGE) != 0
            || memcmp(before_private, private, PAGE) != 0)
            return (printf("seed %llu: %s slot %u changed memory it may not change\n",
                (unsigned long long)seed, a->name, slot), 1);
    }
    return (0);
}

int main(int argc, char **argv)
{
    world_t w;
    FILE *f;
    unsigned long long seed;
    int mutant = argc > 3 && strcmp(argv[3], "mutant") == 0;
    uint32_t count = 0;
    uint32_t fail = 0;

    if (argc < 3)
        return (fprintf(stderr, "usage: grants-rules <acc.wat> <seeds> [mutant]\n"), 2);
    if (open_world(&w, argv[1]))
        return (2);
    f = fopen(argv[2], "r");
    if (f == nullptr)
        return (fprintf(stderr, "grants-rules: cannot open %s\n", argv[2]), 2);
    while (fscanf(f, "%llu", &seed) == 1) {
        count++;
        fail += (uint32_t)check_seed(&w, seed, mutant);
    }
    fclose(f);
    printf("the grants of the accessors: %u seeds, %u fail\n", count, fail);
    wasmtime_store_delete(w.store);
    wasm_engine_delete(w.engine);
    return (fail != 0);
}

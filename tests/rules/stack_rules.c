/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the stack of a call is the setting max_wasm_stack. With 1 byte, the
** first call exhausts the stack. With more bytes, a call returns, and a dive
** deep enough exhausts the stack: each call takes 16 bytes at least. Each
** 256 bytes more of the setting let 1 more call return, at least.
** Usage: stack-rules <seed file>
** Each seed makes the engine of the backend, by wasm_get_engine, with 1 byte
** and with 3 sizes from 16 KiB to 1 MiB, each one at least twice the one
** before it. For each size, it finds the deepest dive that returns. The rule
** runs on a thread of 8 MiB of stack, so each size fits in the thread. Each
** kind of answer must be reached across the seeds, else the rule fails.
*/
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "cut_main.h"
#include "wasm_inside.h"

constexpr int SIZES = 4;
constexpr size_t THREAD_STACK = 8u << 20;
constexpr uint64_t LEAST_FRAME = 16;
constexpr uint64_t MOST_FRAME = 256;

static const char DIVE[] = "(module\n"
    "  (func $down (param $n i32) (result i32)\n"
    "    (if (result i32) (i32.eqz (local.get $n))\n"
    "      (then (i32.const 0))\n"
    "      (else (call $down (i32.sub (local.get $n) (i32.const 1))))))\n"
    "  (func (export \"dive\") (param $n i32) (result i32)\n"
    "    (call $down (local.get $n))))\n";

enum reach : uint8_t {
    REACH_ONE_BYTE,
    REACH_RETURNED,
    REACH_EXHAUSTED,
    REACH_GROWS,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "one-byte", "returned", "exhausted", "grows"
};

static uint32_t reach[REACH_COUNT];

enum answer : uint8_t {
    ANSWER_RETURNED,
    ANSWER_EXHAUSTED,
    ANSWER_FAULT
};

typedef struct {
    backend_t b;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_func_t dive;
} world_t;

typedef struct {
    const char *path;
    int seeds;
    int fails;
} run_t;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static int open_world(world_t *w, uint64_t stack)
{
    wasm_byte_vec_t bin = {};
    wasmtime_module_t *module = nullptr;
    wasmtime_instance_t instance;
    wasmtime_extern_t ext;
    wasm_trap_t *trap = nullptr;
    wasm_engine_t *engine;
    wasmtime_error_t *error;

    memset(w, 0, sizeof(*w));
    w->b.settings.reservation = WASM_FAR;
    w->b.settings.wasm_stack = stack;
    w->b.settings.opt_level = WASMTIME_OPT_LEVEL_SPEED;
    engine = wasm_get_engine(&w->b, (enum wasm_engine)0);
    if (!engine)
        return (1);
    error = wasmtime_wat2wasm(DIVE, sizeof(DIVE) - 1, &bin);
    if (error)
        return (wasmtime_error_delete(error), 1);
    error = wasmtime_module_new(engine, (uint8_t *)bin.data, bin.size, &module);
    wasm_byte_vec_delete(&bin);
    if (error)
        return (wasmtime_error_delete(error), 1);
    w->store = wasmtime_store_new(engine, nullptr, nullptr);
    w->ctx = wasmtime_store_context(w->store);
    error = wasmtime_instance_new(w->ctx, module, nullptr, 0, &instance, &trap);
    wasmtime_module_delete(module);
    if (error || trap)
        return (1);
    if (!wasmtime_instance_export_get(w->ctx, &instance, "dive", 4, &ext))
        return (1);
    w->dive = ext.of.func;
    wasmtime_extern_delete(&ext);
    return (0);
}

static void close_world(world_t *w)
{
    if (w->store)
        wasmtime_store_delete(w->store);
    if (w->b.engines[0])
        wasm_engine_delete(w->b.engines[0]);
}

static enum answer dive(world_t *w, uint32_t depth)
{
    wasmtime_val_t arg = { .kind = WASMTIME_I32, .of.i32 = (int32_t)depth };
    wasmtime_val_t result;
    wasm_trap_t *trap = nullptr;
    wasmtime_trap_code_t code = 0;
    wasmtime_error_t *error = wasmtime_func_call(w->ctx, &w->dive, &arg, 1,
        &result, 1, &trap);
    bool known;

    if (error)
        return (wasmtime_error_delete(error), ANSWER_FAULT);
    if (!trap)
        return (result.of.i32 == 0 ? ANSWER_RETURNED : ANSWER_FAULT);
    known = wasmtime_trap_code(trap, &code);
    wasm_trap_delete(trap);
    return (known && code == WASMTIME_TRAP_CODE_STACK_OVERFLOW
        ? ANSWER_EXHAUSTED : ANSWER_FAULT);
}

/*
** The deepest dive that returns, -1 when the first call exhausts the stack,
** or -2 for a fault or a dive past the bytes of the stack.
*/
static int64_t deepest(world_t *w, uint64_t stack)
{
    uint32_t cap = (uint32_t)(stack / LEAST_FRAME) + 1;
    uint32_t lo = 0;
    uint32_t hi = cap;
    uint32_t mid;
    enum answer a = dive(w, 0);

    if (a != ANSWER_RETURNED)
        return (a == ANSWER_EXHAUSTED ? -1 : -2);
    reach[REACH_RETURNED]++;
    if (dive(w, cap) != ANSWER_EXHAUSTED)
        return (-2);
    reach[REACH_EXHAUSTED]++;
    while (hi - lo > 1) {
        mid = lo + (hi - lo) / 2;
        a = dive(w, mid);
        if (a == ANSWER_FAULT)
            return (-2);
        if (a == ANSWER_RETURNED)
            lo = mid;
        else
            hi = mid;
    }
    return (lo);
}

/* 1 byte, then 3 sizes, each at least twice the one before it. */
static void make_sizes(uint64_t *x, uint64_t *sizes)
{
    sizes[0] = 1;
    sizes[1] = (16 + next(x) % 48) << 10;
    sizes[2] = sizes[1] * 2 + ((next(x) % 128) << 10);
    sizes[3] = sizes[2] * 2 + ((next(x) % 256) << 10);
}

static int check_size(uint64_t seed, uint64_t stack, int64_t *depth)
{
    world_t w;
    int bad = 0;

    if (open_world(&w, stack)) {
        printf("seed %" PRIu64 ": no engine or instance for %" PRIu64
            " bytes\n", seed, stack);
        bad = 1;
    } else {
        *depth = deepest(&w, stack);
    }
    close_world(&w);
    if (bad)
        return (1);
    if (stack == 1 && *depth != -1) {
        printf("seed %" PRIu64 ": a call with a stack of 1 byte did not "
            "exhaust it\n", seed);
        return (1);
    }
    reach[REACH_ONE_BYTE] += stack == 1;
    if (stack > 1 && *depth < 0) {
        printf("seed %" PRIu64 ": a stack of %" PRIu64 " bytes ran no call, or "
            "a dive past its bytes did not exhaust it\n", seed, stack);
        return (1);
    }
    return (0);
}

static int check_seed(uint64_t seed)
{
    uint64_t x = seed * 0x9e3779b97f4a7c15ull + 0x2545f4914f6cdd1dull;
    uint64_t sizes[SIZES];
    int64_t depth[SIZES];
    int64_t more;

    if (!x)
        x = 1;
    make_sizes(&x, sizes);
    for (int i = 0; i < SIZES; i++) {
        if (check_size(seed, sizes[i], &depth[i]))
            return (1);
    }
    for (int i = 2; i < SIZES; i++) {
        more = (int64_t)((sizes[i] - sizes[i - 1]) / MOST_FRAME) - 1;
        if (depth[i] - depth[i - 1] < more) {
            printf("seed %" PRIu64 ": %" PRIu64 " bytes return %" PRId64
                " calls, and %" PRIu64 " bytes %" PRId64 ": %" PRId64
                " more at least\n", seed, sizes[i - 1], depth[i - 1],
                sizes[i], depth[i], more);
            return (1);
        }
        reach[REACH_GROWS]++;
    }
    return (0);
}

static int reached(void)
{
    int missed = 0;

    printf("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        printf(" %s %u", REACH_NAMES[r], reach[r]);
    printf("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            printf("the seeds did not reach %s\n", REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static void run_rule(void *arg)
{
    run_t *r = arg;
    unsigned long long seed;
    FILE *file = fopen(r->path, "r");

    if (!file) {
        r->fails = -1;
        return;
    }
    while (fscanf(file, "%llu", &seed) == 1) {
        r->fails += check_seed(seed);
        r->seeds++;
    }
    fclose(file);
    r->fails += reached();
}

static int rule_main(int argc, char **argv)
{
    run_t r = { argc == 2 ? argv[1] : nullptr, 0, 0 };
    os_thread_t *t;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (!r.path) {
        printf("usage: stack-rules <seeds>\n");
        return (2);
    }
    t = os_thread_start(run_rule, &r, THREAD_STACK);
    if (!t) {
        printf("stack-rules: no thread\n");
        return (2);
    }
    os_thread_join(t);
    if (r.fails < 0) {
        printf("stack-rules: no seed file\n");
        return (2);
    }
    printf("the stack of a call: %d seeds, %d fail\n", r.seeds, r.fails);
    return (r.fails != 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

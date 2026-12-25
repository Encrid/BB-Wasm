/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
**
** Rule cases of the stack pointer after a trap.
** Usage: wasm-adopt-rules <rule> <backend> <seeds> [<cut>]
**   restore: after each trap at a seeded depth, the stack pointer is back at
**            its value of the start of the call that trapped. The first
**            round of each seed moves the stack pointer for good first.
**   lower:   after a trap, each module whose stack the backend cannot put
**            back refuses each later call with the text of the source, and a
**            module with no mutable global, or with a mutable i64
**            __stack_pointer, runs each later call. The call of the i64
**            module finds its stack pointer back at its value.
** The backend is an argument, so a false variant gives the path of the cut
** build, and the name of its cut last: tests/rules/cut_backend.h.
*/
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_backend.h"
#include "cut_backend.h"

constexpr int RULE_ROUNDS = 6;
constexpr uint32_t RULE_DEPTH = 1'000;
constexpr int RULE_LOWER_CALLS = 5;

static const char RULE_LOWERED[] = "did not run: a trap left the stack of the "
    "module lower, and it exports no mutable i32 or i64 __stack_pointer: "
    "link it with -Wl,--export=__stack_pointer, or in Rust "
    "-C link-arg=--export=__stack_pointer";

static const backend_setting_t RULE_SETTINGS[] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 64ll << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } }
};

typedef struct {
    backend_api_t api;
    backend_t *be;
    uint64_t x;
    int32_t args[3];
} rule_t;

typedef struct {
    const char *path;
    bool lowers;
} rule_module_t;

static const rule_module_t RULE_MODULES[] = {
    { MODULE_DIR "/stack-globals.wasm", true },
    { MODULE_DIR "/stack-immutable.wasm", true },
    { MODULE_DIR "/stack-float.wasm", true },
    { MODULE_DIR "/stack-long.wasm", false },
    { MODULE_DIR "/stack-func.wasm", false }
};

static uint64_t next(rule_t *r)
{
    r->x ^= r->x << 13;
    r->x ^= r->x >> 7;
    r->x ^= r->x << 17;
    return (r->x);
}

static int give_arg(void *ud, const uint64_t *args, uint64_t *results)
{
    const rule_t *r = ud;

    results[0] = (uint32_t)r->args[(uint32_t)args[0] % 3];
    return (0);
}

static backend_module_t *compile(rule_t *r, const char *path,
    backend_err_t *err)
{
    FILE *f = fopen(path, "rb");
    backend_source_t source = {};
    void *bytes = nullptr;
    backend_module_t *m = nullptr;

    if (f && !fseek(f, 0, SEEK_END)) {
        source.len = (size_t)ftell(f);
        bytes = malloc(source.len);
        rewind(f);
    }
    if (bytes && fread(bytes, 1, source.len, f) == source.len) {
        source.bytes = bytes;
        m = r->api.module_compile(r->be, &source, err);
    } else
        snprintf(err->text, sizeof(err->text), "cannot read %s", path);
    free(bytes);
    if (f)
        fclose(f);
    return (m);
}

static int call(rule_t *r, backend_instance_t *i, const char *name,
    int32_t *status, backend_err_t *err)
{
    backend_func_t *f = r->api.instance_get_func(i, name, err);

    *status = -1;
    return (f ? r->api.call(f, status, err) : -1);
}

static backend_instance_t *make_dive(rule_t *r, backend_module_t *m,
    backend_err_t *err)
{
    static const enum backend_type one[1] = { BACKEND_I32 };
    static const backend_sig_t sig = { .params = one, .param_count = 1,
        .results = one, .result_count = 1 };
    backend_entry_t entry = { "bridge", "arg", give_arg, r, &sig };
    backend_instance_t *i = r->api.instance_create(m, nullptr, 0, err);

    if (i && r->api.define_func(i, &entry, err)) {
        r->api.instance_destroy(i);
        return (nullptr);
    }
    return (i);
}

static int restore_round(rule_t *r, backend_instance_t *i, uint64_t seed,
    int32_t *start, int round)
{
    backend_err_t err = {};
    int32_t status;

    if (round == 0 || next(r) % 2) {
        r->args[0] = (int32_t)(4'096 + 16 * (next(r) % 60'000));
        if (call(r, i, "move", &status, &err))
            return (printf("seed %" PRIu64 ": move failed: %s\n", seed,
                err.text), 1);
        *start = r->args[0];
    }
    r->args[1] = (int32_t)(next(r) % RULE_DEPTH);
    r->args[2] = (int32_t)(16 * (1 + next(r) % 8));
    if (!call(r, i, "dive", &status, &err))
        return (printf("seed %" PRIu64 ": dive to depth %d did not trap\n",
            seed, r->args[1]), 1);
    if (call(r, i, "after", &status, &err))
        return (printf("seed %" PRIu64 ": a call after a trap failed: %s\n",
            seed, err.text), 1);
    if (status != *start)
        return (printf("seed %" PRIu64 ": after a trap at depth %d the stack "
            "pointer is %d, and it was %d at the start of the call\n", seed,
            r->args[1], status, *start), 1);
    return (0);
}

static int check_restore(rule_t *r, backend_module_t *m, uint64_t seed)
{
    backend_err_t err = {};
    backend_instance_t *i = make_dive(r, m, &err);
    int32_t start = 1;
    int failed = 0;
    int rounds = 1 + (int)(next(r) % RULE_ROUNDS);

    if (!i)
        return (printf("seed %" PRIu64 ": no instance: %s\n", seed, err.text),
            1);
    for (int k = 0; k < rounds && !failed; k++)
        failed = restore_round(r, i, seed, &start, k);
    r->api.instance_destroy(i);
    return (failed);
}

static int lower_calls(rule_t *r, backend_instance_t *i, uint64_t seed,
    const rule_module_t *mod)
{
    backend_err_t err = {};
    int32_t status;
    int calls = 1 + (int)(next(r) % RULE_LOWER_CALLS);
    int refused;

    for (int k = 0; k < calls; k++) {
        err.text[0] = 0;
        refused = call(r, i, "after", &status, &err);
        if (mod->lowers && (!refused || strcmp(err.text, RULE_LOWERED)))
            return (printf("seed %" PRIu64 ": %s, call %d after a trap: %s\n",
                seed, mod->path, k + 1, refused ? err.text : "it ran"), 1);
        if (!mod->lowers && (refused || status != 5))
            return (printf("seed %" PRIu64 ": %s, call %d after a trap: %s\n",
                seed, mod->path, k + 1, refused ? err.text : "a wrong answer"),
                1);
    }
    return (0);
}

static int check_lower_one(rule_t *r, uint64_t seed,
    const rule_module_t *mod)
{
    backend_err_t err = {};
    backend_module_t *m = compile(r, mod->path, &err);
    backend_instance_t *i = m ? r->api.instance_create(m, nullptr, 0, &err)
        : nullptr;
    int32_t status;
    int failed = 1;

    if (!i)
        printf("seed %" PRIu64 ": %s: %s\n", seed, mod->path, err.text);
    else if (call(r, i, "init", &status, &err) || !call(r, i, "fall", &status,
            &err))
        printf("seed %" PRIu64 ": %s: init failed or fall ran\n", seed,
            mod->path);
    else
        failed = lower_calls(r, i, seed, mod);
    if (i)
        r->api.instance_destroy(i);
    if (m)
        r->api.module_destroy(m);
    return (failed);
}

/* Each module on each seed: the seed chooses the count of later calls. */
static int check_lower(rule_t *r, uint64_t seed)
{
    int failed = 0;

    for (size_t k = 0; k < sizeof(RULE_MODULES) / sizeof(RULE_MODULES[0]);
        k++)
        failed |= check_lower_one(r, seed, &RULE_MODULES[k]);
    return (failed);
}

static int run_seeds(rule_t *r, const char *rule, FILE *seeds)
{
    backend_err_t err = {};
    bool restore = !strcmp(rule, "restore");
    backend_module_t *m = restore ? compile(r, MODULE_DIR "/stack-dive.wasm",
        &err) : nullptr;
    unsigned long long seed;
    int count = 0;
    int failed = 0;

    if (restore && !m)
        return (printf("stack-dive.wasm: %s\n", err.text), 1);
    while (fscanf(seeds, "%llu", &seed) == 1) {
        r->x = seed * 2'685'821'657'736'338'717ull + 1;
        count++;
        failed += restore ? check_restore(r, m, seed) : check_lower(r, seed);
    }
    if (m)
        r->api.module_destroy(m);
    printf("%s: %d seeds, %d fail\n", rule, count, failed);
    return (failed || !count);
}

int main(int argc, char **argv)
{
    constexpr uint32_t count = sizeof(RULE_SETTINGS) / sizeof(*RULE_SETTINGS);
    backend_setting_t settings[count + 1];
    rule_t r = {};
    backend_err_t err = {};
    bool known = argc == 4 || argc == 5;
    FILE *seeds = known ? fopen(argv[3], "r") : nullptr;
    void *lib = seeds ? backend_open(argv[2], &r.api, &err) : nullptr;
    int failed = 1;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (!known || (strcmp(argv[1], "restore") && strcmp(argv[1], "lower")))
        printf("usage: wasm-adopt-rules restore|lower <backend> <seeds> "
            "[<cut>]\n");
    else if (!seeds)
        printf("cannot read the seeds %s\n", argv[3]);
    else if (!lib)
        printf("backend %s: %s\n", argv[2], err.text);
    else if (!(r.be = r.api.backend_create(settings, cut_settings(
            RULE_SETTINGS, count, argc == 5 ? argv[4] : nullptr, settings),
            &err)))
        printf("backend_create: %s\n", err.text);
    else
        failed = run_seeds(&r, argv[1], seeds);
    if (r.be)
        r.api.backend_destroy(r.be);
    if (lib)
        backend_close(lib);
    if (seeds)
        fclose(seeds);
    return (failed);
}

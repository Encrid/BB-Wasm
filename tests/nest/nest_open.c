/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut_backend.h"
#include "nest.h"

int nest_host(void *ud, const uint64_t *args, uint64_t *results);
int nest_late(void *ud, const uint64_t *args, uint64_t *results);
int nest_via(void *ud, const uint64_t *args, uint64_t *results);
int nest_thread_late(void *ud, const uint64_t *args, uint64_t *results);

constexpr uint32_t NEST_SETTING_COUNT = 7;

static const backend_setting_t NEST_SETTINGS[NEST_SETTING_COUNT] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 64 << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT,
        .v = { .i = NEST_WASM_STACK } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = NEST_MARGIN } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } }
};

static const enum backend_type NEST_I32[1] = { BACKEND_I32 };

static const char *const NEST_FUNCS[6] = { "outer_time", "outer_work",
    "short", "inner", "spin_time", "spin_work" };

/*
** Compiles the module of the rule, with a work limit and a timeout, or with
** a timeout only for the plain module that passes calls on.
*/
static backend_module_t *compile(nest_t *n, uint32_t demands)
{
    backend_source_t source = { .demands = demands };
    FILE *f = fopen(MODULE_DIR "/nest.wasm", "rb");
    static uint8_t bytes[4'096];
    backend_module_t *m = nullptr;

    if (f) {
        source.len = fread(bytes, 1, sizeof(bytes), f);
        (void)fclose(f);
    }
    source.bytes = bytes;
    if (source.len > 0 && source.len < sizeof(bytes))
        m = n->api.module_compile(n->be, &source, &n->err);
    return (m);
}

/*
** A spin that no limit stops ends after the time late. With no cut it is far
** past each limit, so a machine that is slow to run the watchdog fails no
** seed. With a cut, spins end late, so the time is short.
*/
int nest_open(nest_t *n, const char *build)
{
    char path[512];
    const char *cut = strcmp(build, "whole") ? build : nullptr;
    backend_setting_t settings[NEST_SETTING_COUNT + 1];
    uint32_t count = cut_settings(NEST_SETTINGS, NEST_SETTING_COUNT, cut,
        settings);

    n->late = cut ? NEST_LATE_CUT : NEST_LATE;
    n->t_late = cut ? NEST_THREAD_LATE_CUT : NEST_THREAD_LATE;
    snprintf(path, sizeof(path), "%s/bridge_wasm%s%s", BACKEND_DIR,
        cut ? "_cut" : "", LIBRARY);
    n->lib = backend_open(path, &n->api, &n->err);
    if (n->lib)
        n->be = n->api.backend_create(settings, count, &n->err);
    if (n->be)
        n->m = compile(n, BACKEND_WORK_LIMIT | BACKEND_TIMEOUT);
    if (n->m)
        n->plain = compile(n, BACKEND_TIMEOUT);
    if (!n->plain)
        return (printf("FAIL: %s: %s\n", path, n->err.text), 1);
    return (0);
}

/*
** Makes an instance with the 3 host entries. The late entry of the instance
** of the thread input waits for the main thread: nest_thread_late.
*/
backend_instance_t *nest_instance(nest_t *n, backend_module_t *m,
    bool thread)
{
    backend_sig_t sig = { .params = NEST_I32, .param_count = 1,
        .results = NEST_I32, .result_count = 1 };
    backend_sig_t none = { .results = NEST_I32, .result_count = 1 };
    backend_entry_t nest = { "bridge", "nest", nest_host, n, &sig };
    backend_entry_t late = { "bridge", "late", thread ? nest_thread_late
        : nest_late, n, &none };
    backend_entry_t via = { "bridge", "via", nest_via, n, &none };
    backend_instance_t *i = n->api.instance_create(m, nullptr, 0, &n->err);

    if (i && (n->api.define_func(i, &nest, &n->err)
        || n->api.define_func(i, &late, &n->err)
        || n->api.define_func(i, &via, &n->err))) {
        n->api.instance_destroy(i);
        i = nullptr;
    }
    if (!i)
        printf("FAIL: no instance: %s\n", n->err.text);
    return (i);
}

static int get_funcs(nest_t *n, backend_instance_t *i, backend_func_t **f)
{
    uint32_t k = 0;

    while (k < 6 && (f[k] = n->api.instance_get_func(i, NEST_FUNCS[k],
        &n->err)))
        k++;
    if (k < 6)
        return (printf("FAIL: no function: %s\n", n->err.text), 1);
    return (0);
}

static void drop_instances(nest_t *n)
{
    if (n->i)
        n->api.instance_destroy(n->i);
    if (n->other)
        n->api.instance_destroy(n->other);
    if (n->pass)
        n->api.instance_destroy(n->pass);
    n->i = nullptr;
    n->other = nullptr;
    n->pass = nullptr;
}

/*
** Makes the 3 instances of a seed: the instance of the outer calls, another
** instance of the same module, and an instance of the plain module.
*/
int nest_make_instance(nest_t *n)
{
    drop_instances(n);
    n->i = nest_instance(n, n->m, false);
    n->other = n->i ? nest_instance(n, n->m, false) : nullptr;
    n->pass = n->other ? nest_instance(n, n->plain, false) : nullptr;
    n->f_pass = n->pass ? n->api.instance_get_func(n->pass, "pass", &n->err)
        : nullptr;
    if (!n->f_pass)
        return (printf("FAIL: no pass: %s\n", n->err.text), 1);
    return (get_funcs(n, n->i, n->f) || get_funcs(n, n->other, n->f_other));
}

void nest_close(nest_t *n)
{
    drop_instances(n);
    if (n->plain)
        n->api.module_destroy(n->plain);
    if (n->m)
        n->api.module_destroy(n->m);
    if (n->be)
        n->api.backend_destroy(n->be);
    if (n->lib)
        backend_close(n->lib);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "adopt.h"

static const enum backend_type ADOPT_RESULTS[1] = { BACKEND_I32 };

static int ping([[maybe_unused]] void *ud, const uint64_t *args,
    uint64_t *results)
{
    results[0] = args[0] + args[1];
    return (0);
}

static backend_instance_t *make_host(adopt_t *t, backend_module_t **host,
    enum backend_capability demands)
{
    backend_sig_t sig = { .params = t->in.params,
        .param_count = t->in.param_count, .results = ADOPT_RESULTS,
        .result_count = 1 };
    backend_entry_t entry = { t->in.module, t->in.field, ping, nullptr,
        &sig };
    backend_instance_t *i = nullptr;

    *host = adopt_compile(t, MODULE_DIR "/host.wasm", demands, &t->err);
    if (*host)
        i = t->api.instance_create(*host, nullptr, 0, &t->err);
    if (i && t->api.define_func(i, &entry, &t->err))
        return (nullptr);
    return (i);
}

static int find_stub([[maybe_unused]] void *ud,
    [[maybe_unused]] const uint64_t *args, uint64_t *results)
{
    results[0] = 7;
    return (0);
}

static int check_import(adopt_t *t, const char *name, const char *path,
    uint32_t params, uint32_t set)
{
    static const enum backend_type two[2] = { BACKEND_I32, BACKEND_I32 };
    backend_sig_t sig = { .params = two, .param_count = params,
        .results = two, .result_count = 1 };
    backend_entry_t entry = { "bridge", name, find_stub, nullptr, &sig };
    backend_module_t *m = adopt_compile(t, path, 0, &t->err);
    backend_instance_t *i = m ? t->api.instance_create(m, nullptr, 0,
        &t->err) : nullptr;
    int32_t status = -1;

    if (!i)
        return (adopt_fail("%s did not make an instance: %s", path,
            t->err.text));
    if (set)
        (void)t->api.define_func(i, &entry, &t->err);
    if (adopt_run(t, i, "init", &status))
        printf("a module that imports %s, unset: %s\n", name, t->err.text);
    else
        printf("a module that imports %s, set: answered %d\n", name, status);
    t->api.instance_destroy(i);
    t->api.module_destroy(m);
    return (0);
}

static int check_find(adopt_t *t)
{
    (void)check_import(t, "find", MODULE_DIR "/seek.wasm", 1, t->in.find);
    return (check_import(t, "queued", MODULE_DIR "/queue.wasm", 2,
        t->in.queued));
}

int adopt_check_host_function(adopt_t *t)
{
    backend_module_t *host;
    backend_instance_t *i = make_host(t, &host, 0);
    int32_t status = -1;

    if (!i || adopt_run(t, i, "init", &status) || status != 16)
        return (adopt_fail("a host function: %d: %s", status, t->err.text));
    printf("a host function: called with an i32 and an i64, answered %d\n",
        status);
    t->api.instance_destroy(i);
    t->api.module_destroy(host);
    return (check_find(t));
}

static int call_timed(adopt_t *t, backend_instance_t *i, backend_func_t *f,
    int32_t *status)
{
    int k = 0;

    while (k < 20'000) {
        t->api.instance_set_timeout(i, 1'000'000'000ull);
        if (t->api.call(f, status, &t->err) || *status != 16)
            return (k);
        k++;
    }
    return (k);
}

int adopt_check_timed_calls(adopt_t *t)
{
    backend_module_t *timed;
    backend_instance_t *i = make_host(t, &timed, BACKEND_TIMEOUT);
    backend_func_t *f = nullptr;
    int32_t status = -1;
    int k;

    if (i)
        f = t->api.instance_get_func(i, t->in.timed, &t->err);
    if (!f)
        return (adopt_fail("timed calls: %s", t->err.text));
    k = call_timed(t, i, f, &status);
    if (k < 20'000)
        return (adopt_fail("timed call %d: %d: %s", k, status, t->err.text));
    printf("20000 timed calls back to back: none interrupted\n");
    t->api.instance_destroy(i);
    t->api.module_destroy(timed);
    return (0);
}

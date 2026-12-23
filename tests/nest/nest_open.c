/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nest.h"

int nest_host(void *ud, const uint64_t *args, uint64_t *results);
int nest_late(void *ud, const uint64_t *args, uint64_t *results);

static const backend_setting_t NEST_SETTINGS[7] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 64 << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } }
};

static const enum backend_type NEST_I32[1] = { BACKEND_I32 };

static const char *const NEST_FUNCS[6] = { "outer_time", "outer_work",
    "short", "inner", "spin_time", "spin_work" };

static backend_module_t *compile(nest_t *n)
{
    backend_source_t source = { .demands = BACKEND_WORK_LIMIT
        | BACKEND_TIMEOUT };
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

int nest_open(nest_t *n, const char *build)
{
    char path[512];

    snprintf(path, sizeof(path), "%s/bridge_wasm%s%s%s", BACKEND_DIR,
        strcmp(build, "whole") ? "_" : "", strcmp(build, "whole") ? build
        : "", LIBRARY);
    n->lib = backend_open(path, &n->api, &n->err);
    if (n->lib)
        n->be = n->api.backend_create(NEST_SETTINGS, 7, &n->err);
    if (n->be)
        n->m = compile(n);
    if (!n->m)
        return (printf("FAIL: %s: %s\n", path, n->err.text), 1);
    return (0);
}

int nest_make_instance(nest_t *n)
{
    backend_sig_t sig = { .params = NEST_I32, .param_count = 1,
        .results = NEST_I32, .result_count = 1 };
    backend_sig_t none = { .results = NEST_I32, .result_count = 1 };
    backend_entry_t nest = { "bridge", "nest", nest_host, n, &sig };
    backend_entry_t late = { "bridge", "late", nest_late, n, &none };
    uint32_t k = 0;

    if (n->i)
        n->api.instance_destroy(n->i);
    n->i = n->api.instance_create(n->m, nullptr, 0, &n->err);
    if (!n->i || n->api.define_func(n->i, &nest, &n->err)
        || n->api.define_func(n->i, &late, &n->err))
        return (printf("FAIL: no instance: %s\n", n->err.text), 1);
    while (k < 6 && (n->f[k] = n->api.instance_get_func(n->i, NEST_FUNCS[k],
        &n->err)))
        k++;
    if (k < 6)
        return (printf("FAIL: no function: %s\n", n->err.text), 1);
    return (0);
}

void nest_close(nest_t *n)
{
    if (n->i)
        n->api.instance_destroy(n->i);
    if (n->m)
        n->api.module_destroy(n->m);
    if (n->be)
        n->api.backend_destroy(n->be);
    if (n->lib)
        backend_close(n->lib);
}

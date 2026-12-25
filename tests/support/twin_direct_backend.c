/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "os.h"
#include "twin_direct.h"

static const backend_setting_t TWIN_WASM[8] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 32 << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } },
    { .key = "cut_unsaid", .kind = BACKEND_STRING, .v = { .s = "WASM_CUT_HEADER_ANY" } }
};

static void *read_module(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    void *data = nullptr;

    if (f && !fseek(f, 0, SEEK_END)) {
        *len = (size_t)ftell(f);
        data = !fseek(f, 0, SEEK_SET) ? malloc(*len) : nullptr;
    }
    if (data && fread(data, 1, *len, f) != *len) {
        free(data);
        data = nullptr;
    }
    if (f)
        fclose(f);
    return (data);
}

static unsigned char *reserve(twin_direct_t *t)
{
    uint64_t shape[3];

    t->api.memory_get_shape(t->be, &shape[0], &shape[1], &shape[2]);
    t->reserved = (size_t)(shape[0] + shape[1]);
    return (os_reserve(t->reserved, TWIN_BLOCK));
}

int twin_direct_open(twin_direct_t *t, twin_use_t use, backend_err_t *err)
{
    const char *paths[] = { "twin-check", "twin-check", "twin-rows",
        "twin-rows-blind" };
    bool blind = use == TWIN_HEADERS_BLIND;
    backend_source_t source = {};
    char path[256];

    snprintf(path, sizeof(path), "%s/%s.wasm", MODULE_DIR, paths[use]);
    t->lib = backend_open(blind ? BACKEND_CUT_PATH : BACKEND_PATH, &t->api, err);
    t->be = t->lib ? t->api.backend_create(TWIN_WASM, blind ? 8 : 7, err) : nullptr;
    t->block = t->be ? reserve(t) : nullptr;
    t->memory = t->block ? t->api.memory_adopt(t->be, t->block, TWIN_BLOCK,
        err) : nullptr;
    source.bytes = t->memory ? read_module(path, &source.len) : nullptr;
    t->module = source.bytes ? t->api.module_compile(t->be, &source, err)
        : nullptr;
    free((void *)source.bytes);
    return (!t->module);
}

void twin_direct_close(twin_direct_t *t)
{
    if (t->module)
        t->api.module_destroy(t->module);
    if (t->memory)
        t->api.memory_release(t->memory);
    if (t->be)
        t->api.backend_destroy(t->be);
    if (t->block)
        os_release(t->block, t->reserved);
    if (t->lib)
        backend_close(t->lib);
}

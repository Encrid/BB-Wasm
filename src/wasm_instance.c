/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_abi.h"
#include "wasm_inside.h"

BACKEND_EXPORT void instance_destroy(backend_instance_t *i)
{
    backend_func_t *f = i->funcs;

    while (f) {
        i->funcs = f->next;
        free(f);
        f = i->funcs;
    }
    wasmtime_linker_delete(i->linker);
    wasmtime_store_delete(i->store);
    free(i);
}

static void open_store(backend_instance_t *i, backend_module_t *m,
    uint32_t lent)
{
    i->b = m->b;
    i->m = m;
    i->engine = wasm_get_engine(m->b, m->kind);
    i->store = wasmtime_store_new(i->engine, nullptr, nullptr);
    i->ctx = wasmtime_store_context(i->store);
    i->linker = wasmtime_linker_new(i->engine);
    i->memory_limit = -1;
    i->element_limit = -1;
    i->memories = (int64_t)lent + WASM_OWN;
    wasm_set_limits(i);
    instance_set_work_limit(i, WASM_FUEL);
    if (m->kind & WASM_INTERRUPTIBLE)
        wasmtime_context_set_epoch_deadline(i->ctx, WASM_FAR);
}

static wasmtime_error_t *give_memory(backend_instance_t *i,
    const backend_memory_import_t *mi, wasm_trap_t **trap)
{
    wasmtime_extern_t item = {};
    wasmtime_error_t *error = wasm_adopt_into(i, mi->memory, &item, trap);

    if (error || *trap)
        return (error);
    error = wasmtime_linker_define(i->linker, i->ctx, mi->ns, strlen(mi->ns),
        mi->field, strlen(mi->field), &item);
    wasmtime_extern_delete(&item);
    return (error);
}

static bool knows_header(const backend_memory_import_t *memories,
    uint32_t count, backend_err_t *err)
{
    uint32_t size = sizeof(bridge_header_t);
    uint32_t k = 0;

    while (k < count) {
        if (!strcmp(memories[k].field, BRIDGE_PRIVATE))
            memcpy(&size, (const uint8_t *)memories[k].memory->ptr
                + offsetof(bridge_header_t, size), sizeof(size));
        k++;
    }
    if (size == sizeof(bridge_header_t))
        return (true);
    snprintf(err->text, sizeof(err->text), "the header has %u bytes, and "
        "this backend knows only a header of %u", size,
        (uint32_t)sizeof(bridge_header_t));
    return (false);
}

BACKEND_EXPORT backend_instance_t *instance_create(backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    backend_instance_t *i;
    wasmtime_error_t *error = nullptr;
    wasm_trap_t *trap = nullptr;
    uint32_t k = 0;

    if (!knows_header(memories, count, err))
        return (nullptr);
    i = calloc(1, sizeof(*i));
    if (!i) {
        wasm_fail(err, WASM_NO_MEMORY, nullptr, nullptr);
        return (nullptr);
    }
    open_store(i, m, count);
    while (k < count && !error && !trap)
        error = give_memory(i, &memories[k++], &trap);
    if (!error && !trap)
        return (i);
    wasm_fail(err, "cannot give a module the memory it imports", error, trap);
    instance_destroy(i);
    return (nullptr);
}

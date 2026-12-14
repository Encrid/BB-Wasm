/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "wasm_inside.h"

static int copy_memory(backend_instance_t *to, const backend_instance_t *from,
    const wasmtime_memory_t *source, const wasmtime_memory_t *target)
{
    size_t size = wasmtime_memory_data_size(from->ctx, source);
    size_t had = wasmtime_memory_data_size(to->ctx, target);
    uint64_t pages = 0;
    wasmtime_error_t *error = nullptr;

    if (size > had)
        error = wasmtime_memory_grow(to->ctx, target,
            (size - had + WASM_PAGE - 1u) / WASM_PAGE, &pages);
    if (error) {
        wasm_drop(error);
        return (1);
    }
    memcpy(wasmtime_memory_data(to->ctx, target),
        wasmtime_memory_data(from->ctx, source), size);
    return (0);
}

static int copy_global(backend_instance_t *to, const backend_instance_t *from,
    const wasmtime_global_t *source, const wasmtime_global_t *target)
{
    wasm_globaltype_t *type = wasmtime_global_type(from->ctx, source);
    bool mutable = wasm_globaltype_mutability(type) == WASM_VAR;
    wasmtime_val_t value;
    wasmtime_error_t *error;

    wasm_globaltype_delete(type);
    if (!mutable)
        return (0);
    wasmtime_global_get(from->ctx, source, &value);
    error = wasmtime_global_set(to->ctx, target, &value);
    if (!error)
        return (0);
    wasm_drop(error);
    return (1);
}

static int copy_kind(backend_instance_t *to, const backend_instance_t *from,
    const wasmtime_extern_t *item, const wasmtime_extern_t *target)
{
    if (target->kind != item->kind)
        return (1);
    if (item->kind == WASMTIME_EXTERN_MEMORY)
        return (copy_memory(to, from, &item->of.memory, &target->of.memory));
    return (copy_global(to, from, &item->of.global, &target->of.global));
}

static int copy_export(backend_instance_t *to, const backend_instance_t *from,
    size_t index)
{
    wasmtime_extern_t item;
    wasmtime_extern_t target;
    char *name;
    size_t len;
    int failed = 0;

    if (!wasmtime_instance_export_nth(from->ctx, &from->instance, index, &name,
        &len, &item))
        return (-1);
    if (item.kind == WASMTIME_EXTERN_MEMORY
        || item.kind == WASMTIME_EXTERN_GLOBAL) {
        failed = 1;
        if (wasmtime_instance_export_get(to->ctx, &to->instance, name, len,
            &target)) {
            failed = copy_kind(to, from, &item, &target);
            wasmtime_extern_delete(&target);
        }
    }
    wasmtime_extern_delete(&item);
    return (failed);
}

BACKEND_EXPORT int instance_copy(backend_instance_t *to,
    const backend_instance_t *from, backend_err_t *err)
{
    int failed = 0;

    if (!from->instantiated)
        return (0);
    if (wasm_instantiate(to, err))
        return (1);
    for (size_t k = 0; failed == 0; k++)
        failed = copy_export(to, from, k);
    if (failed < 0)
        return (0);
    snprintf(err->text, sizeof(err->text), "cannot copy the own memory "
        "and the globals of the module into a new instance");
    return (1);
}

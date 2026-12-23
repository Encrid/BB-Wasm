/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "wasm_inside.h"

static bool is_stack(backend_instance_t *i, const wasmtime_global_t *g)
{
    wasm_globaltype_t *type = wasmtime_global_type(i->ctx, g);
    wasm_valkind_t kind = wasm_valtype_kind(wasm_globaltype_content(type));
    bool changes = wasm_globaltype_mutability(type) == WASM_VAR;

    wasm_globaltype_delete(type);
    return (changes && (kind == WASM_I32 || kind == WASM_I64));
}

void wasm_keep_stack(backend_instance_t *i)
{
    wasmtime_extern_t item = {};
    bool found = wasmtime_instance_export_get(i->ctx, &i->instance,
        WASM_STACK, strlen(WASM_STACK), &item);

    i->stacked = found && item.kind == WASMTIME_EXTERN_GLOBAL
        && (WASM_STACK_OLD || is_stack(i, &item.of.global));
    if (i->stacked)
        i->stack = item.of.global;
    if (i->stacked && WASM_SAVE_ONCE)
        wasmtime_global_get(i->ctx, &i->stack, &i->stack_start);
    wasmtime_extern_delete(&item);
}

void wasm_save_stack(backend_instance_t *i)
{
    if (i->stacked && !WASM_SAVE_ONCE)
        wasmtime_global_get(i->ctx, &i->stack, &i->stack_start);
}

void wasm_mend_stack(backend_instance_t *i)
{
    wasmtime_error_t *error = nullptr;
    bool lower = !i->stacked && (i->m->mutables || WASM_LOWER_ALL);

    if (i->stacked && !WASM_NO_RESTORE)
        error = wasmtime_global_set(i->ctx, &i->stack, &i->stack_start);
    lower |= error && !WASM_STACK_OLD;
    wasm_drop(error);
    if (lower && !WASM_NO_LOWER)
        i->lowered = true;
}

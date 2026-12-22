/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "wasm_inside.h"

void wasm_keep_stack(backend_instance_t *i)
{
    wasmtime_extern_t item = {};
    bool found = wasmtime_instance_export_get(i->ctx, &i->instance,
        WASM_STACK, strlen(WASM_STACK), &item);

    i->stacked = found && item.kind == WASMTIME_EXTERN_GLOBAL;
    if (i->stacked) {
        i->stack = item.of.global;
        wasmtime_global_get(i->ctx, &i->stack, &i->stack_start);
    }
    wasmtime_extern_delete(&item);
}

void wasm_mend_stack(backend_instance_t *i)
{
    if (i->stacked)
        wasm_drop(wasmtime_global_set(i->ctx, &i->stack, &i->stack_start));
    else if (i->m->mutables)
        i->lowered = true;
}

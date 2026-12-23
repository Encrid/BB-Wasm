/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

BACKEND_EXPORT void instance_set_work_limit(backend_instance_t *i,
    uint64_t units)
{
    i->work = WASM_NO_METER ? WASM_FUEL : units;
    if (WASM_WORK_NOW && (i->m->kind & WASM_METERED))
        wasm_drop(wasmtime_context_set_fuel(i->ctx, units));
}

BACKEND_EXPORT void instance_set_timeout(backend_instance_t *i, uint64_t nanos)
{
    i->deadline = WASM_NO_TIMEOUT ? 0 : nanos;
}

void wasm_set_limits(backend_instance_t *i)
{
    int64_t bytes = WASM_NO_MEMORY_LIMIT ? -1 : i->memory_limit;
    int64_t tables = WASM_NO_TABLE_COUNT ? -1 : WASM_OWN;
    int64_t memories = WASM_NO_MEMORY_COUNT ? -1 : i->memories;

    wasmtime_store_limiter(i->store, bytes, i->element_limit, -1, tables,
        memories);
}

BACKEND_EXPORT void instance_set_memory_limit(backend_instance_t *i,
    uint64_t bytes)
{
    i->memory_limit = (int64_t)bytes;
    wasm_set_limits(i);
}

BACKEND_EXPORT void instance_set_element_limit(backend_instance_t *i,
    uint64_t elements)
{
    i->element_limit = (int64_t)elements;
    wasm_set_limits(i);
}

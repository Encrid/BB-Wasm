/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

void wasm_take_fuel(backend_instance_t *i, wasm_around_t *a)
{
    const wasm_around_t *o = a->around;
    uint64_t own = i->work;

    i->work = WASM_FUEL;
    a->charged = o && (o->i->m->kind & WASM_METERED);
    if (a->charged)
        wasm_drop(wasmtime_context_get_fuel(o->i->ctx, &a->fuel));
    if (a->charged && a->fuel < own && !WASM_NO_FUEL_MIN)
        own = a->fuel;
    a->given = own;
    if (i->m->kind & WASM_METERED)
        wasm_drop(wasmtime_context_set_fuel(i->ctx, own));
}

void wasm_give_fuel(backend_instance_t *i, const wasm_around_t *a)
{
    bool metered = i->m->kind & WASM_METERED;
    uint64_t left = a->given;
    uint64_t used;

    if (metered)
        wasm_drop(wasmtime_context_get_fuel(i->ctx, &left));
    used = WASM_NO_CHARGE ? 0 : a->given - left;
    if (a->charged && !WASM_NO_FUEL_BACK)
        wasm_drop(wasmtime_context_set_fuel(a->around->i->ctx,
            used < a->fuel ? a->fuel - used : 0));
    else if (metered)
        wasm_drop(wasmtime_context_set_fuel(i->ctx, WASM_FUEL));
}

void wasm_set_deadline(backend_instance_t *i, uint64_t until)
{
    wasmtime_context_set_epoch_deadline(i->ctx, until ? 1 : WASM_FAR);
    if (until && os_get_now() >= until)
        wasmtime_context_set_epoch_deadline(i->ctx, 0);
}

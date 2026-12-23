/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

void wasm_take_fuel(backend_instance_t *i, wasm_around_t *a)
{
    const wasm_around_t *o = a->around;
    bool metered = i->m->kind & WASM_METERED;
    uint64_t own = i->work;

    i->work = WASM_FUEL;
    while (o && !(o->i->m->kind & WASM_METERED))
        o = WASM_NO_PAYER ? nullptr : o->around;
    a->payer = metered ? o : nullptr;
    if (a->payer)
        wasm_drop(wasmtime_context_get_fuel(o->i->ctx, &a->fuel));
    if (a->payer && a->fuel < own && !WASM_NO_FUEL_MIN)
        own = a->fuel;
    a->given = own;
    if (metered && !(WASM_NO_REFILL && own == WASM_FUEL))
        wasm_drop(wasmtime_context_set_fuel(i->ctx, own));
}

void wasm_give_fuel(backend_instance_t *i, const wasm_around_t *a)
{
    bool metered = i->m->kind & WASM_METERED;
    bool back = a->payer && !WASM_NO_FUEL_BACK;
    uint64_t left = a->given;
    uint64_t used;

    if (metered)
        wasm_drop(wasmtime_context_get_fuel(i->ctx, &left));
    used = WASM_NO_CHARGE ? 0 : a->given - left;
    if (metered && (!back || a->payer->i != i) && !WASM_NO_REFILL)
        wasm_drop(wasmtime_context_set_fuel(i->ctx, WASM_FUEL));
    if (back)
        wasm_drop(wasmtime_context_set_fuel(a->payer->i->ctx,
            used < a->fuel ? a->fuel - used : 0));
}

void wasm_set_deadline(backend_instance_t *i, uint64_t until)
{
    i->until = until;
    wasmtime_context_set_epoch_deadline(i->ctx, until ? 1 : WASM_FAR);
    if (until && os_get_now() >= until)
        wasmtime_context_set_epoch_deadline(i->ctx, 0);
}

void wasm_arm_deadline(backend_instance_t *i, const wasm_around_t *a)
{
    if (!(i->m->kind & WASM_INTERRUPTIBLE))
        return;
    if (a->around)
        wasm_set_deadline(i, a->until);
    else {
        i->until = WASM_OLD_END && i->until ? i->until : a->until;
        wasmtime_context_set_epoch_deadline(i->ctx, a->until ? 1 : WASM_FAR);
    }
}

wasmtime_error_t *wasm_on_epoch([[maybe_unused]] wasmtime_context_t *ctx,
    void *data, uint64_t *delta, wasmtime_update_deadline_kind_t *kind)
{
    const backend_instance_t *i = data;

    *kind = WASMTIME_UPDATE_DEADLINE_CONTINUE;
    *delta = 1;
    if (WASM_ANY_EPOCH || os_get_now() >= i->until)
        return (wasmtime_error_new("wasm trap: interrupt"));
    return (nullptr);
}

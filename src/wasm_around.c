/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

static void watch(backend_t *b, uint64_t thread)
{
    const wasm_around_t *best = nullptr;

    for (const wasm_around_t *a = b->running; a; a = a->next)
        if (a->id && (!best || a->until < best->until)
            && (!WASM_OWN_THREAD || a->thread == thread))
            best = a;
    b->active = best ? best->id : 0;
    b->until = best ? best->until : b->until;
    b->ticking = best ? best->i->engine : b->ticking;
}

static void link_call(backend_instance_t *i, wasm_around_t *a, uint64_t nanos)
{
    backend_t *b = i->b;
    uint64_t own = nanos ? os_get_now() + nanos : 0;
    wasm_around_t *o = nullptr;

    os_mutex_lock(b->lock);
    for (o = b->running; o && o->thread != a->thread; o = o->next)
        ;
    a->around = o;
    a->until = o && !WASM_NO_TIME_MIN ? o->until : 0;
    if (own && (!a->until || own < a->until))
        a->until = own;
    if (a->until && (i->m->kind & WASM_INTERRUPTIBLE))
        a->id = ++b->calls;
    a->next = b->running;
    b->running = a;
    watch(b, a->thread);
    os_mutex_unlock(b->lock);
}

static void unlink_call(backend_t *b, const wasm_around_t *a)
{
    wasm_around_t **at = &b->running;

    os_mutex_lock(b->lock);
    while (*at && *at != a)
        at = &(*at)->next;
    if (*at)
        *at = a->next;
    if (!WASM_NO_WATCH_BACK)
        watch(b, a->thread);
    else if (a->id && b->active == a->id)
        b->active = 0;
    os_mutex_unlock(b->lock);
}

void wasm_arm(backend_instance_t *i, wasm_around_t *a)
{
    uint64_t nanos = i->deadline;

    *a = (wasm_around_t){ .i = i, .thread = os_get_thread_id() };
    i->deadline = 0;
    link_call(i, a, nanos);
    if (a->id)
        os_event_set(i->b->wake);
    wasm_take_fuel(i, a);
    if ((i->m->kind & WASM_INTERRUPTIBLE) && a->around)
        wasm_set_deadline(i, a->until);
    else if (i->m->kind & WASM_INTERRUPTIBLE) {
        i->until = a->until;
        wasmtime_context_set_epoch_deadline(i->ctx, a->until ? 1 : WASM_FAR);
    }
}

void wasm_disarm(backend_instance_t *i, const wasm_around_t *a)
{
    const wasm_around_t *o = a->around;

    unlink_call(i->b, a);
    if (a->id)
        os_event_set(i->b->wake);
    wasm_give_fuel(i, a);
    while (o && o->i != i)
        o = o->around;
    if (o && (i->m->kind & WASM_INTERRUPTIBLE) && !WASM_NO_TIME_BACK)
        wasm_set_deadline(i, o->until);
}

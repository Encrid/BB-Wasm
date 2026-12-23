/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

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
    a->timed = a->until && (i->m->kind & WASM_INTERRUPTIBLE);
    a->next = b->running;
    b->running = a;
    wasm_arm_deadline(i, a);
    wasm_pick_watch(b, a->thread);
    os_mutex_unlock(b->lock);
}

static void unlink_call(backend_t *b, const wasm_around_t *a)
{
    wasm_around_t **at = &b->running;

    os_mutex_lock(b->lock);
    while (*at != a)
        at = &(*at)->next;
    *at = a->next;
    if (!WASM_NO_WATCH_BACK)
        wasm_pick_watch(b, a->thread);
    else {
        b->until = 0;
        b->rung = false;
    }
    os_mutex_unlock(b->lock);
}

void wasm_arm(backend_instance_t *i, wasm_around_t *a)
{
    uint64_t nanos = i->deadline;

    *a = (wasm_around_t){ .i = i, .thread = os_get_thread_id() };
    i->deadline = 0;
    link_call(i, a, nanos);
    if (a->timed)
        os_event_set(i->b->wake);
    wasm_take_fuel(i, a);
}

void wasm_disarm(backend_instance_t *i, const wasm_around_t *a)
{
    const wasm_around_t *o = a->around;

    unlink_call(i->b, a);
    if (a->timed)
        os_event_set(i->b->wake);
    wasm_give_fuel(i, a);
    while (o && o->i != i)
        o = o->around;
    if (o && !WASM_NO_TIME_BACK)
        wasm_set_deadline(i, o->until);
}

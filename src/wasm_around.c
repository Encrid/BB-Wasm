/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

static thread_local wasm_around_t *latest;

static void bound_call(wasm_around_t *a, uint64_t nanos)
{
    const backend_instance_t *i = a->i;
    uint64_t now = nanos ? os_get_now() : 0;
    uint64_t own = nanos > UINT64_MAX - now && !WASM_END_WRAP ? UINT64_MAX
        : now + nanos;
    wasm_around_t *o = latest;

    while (o && o->i->b != i->b && !WASM_ANY_BACKEND)
        o = o->outer;
    a->around = o;
    a->until = o && !WASM_NO_TIME_MIN ? o->until : 0;
    if (own && (!a->until || own < a->until))
        a->until = own;
    a->timed = a->until && (i->m->kind & WASM_INTERRUPTIBLE);
    a->outer = latest;
    latest = a;
}

static void link_call(wasm_around_t *a)
{
    backend_t *b = a->i->b;

    if (!a->timed && !WASM_LOCK_ALL) {
        wasm_arm_deadline(a->i, a);
        return;
    }
    a->thread = os_get_thread_id();
    os_mutex_lock(b->lock);
    a->next = b->running;
    b->running = a;
    wasm_arm_deadline(a->i, a);
    wasm_pick_watch(b, a->thread);
    os_mutex_unlock(b->lock);
    os_event_set(b->wake);
}

static void unlink_call(backend_t *b, const wasm_around_t *a)
{
    wasm_around_t **at = &b->running;

    latest = a->outer;
    if (!a->timed && !WASM_LOCK_ALL)
        return;
    os_mutex_lock(b->lock);
    while (*at != a && !WASM_FIRST_OFF)
        at = &(*at)->next;
    *at = a->next;
    if (!WASM_NO_WATCH_BACK)
        wasm_pick_watch(b, a->thread);
    else
        b->until = 0;
    os_mutex_unlock(b->lock);
    os_event_set(b->wake);
}

void wasm_arm(backend_instance_t *i, wasm_around_t *a)
{
    uint64_t nanos = i->deadline;

    *a = (wasm_around_t){ .i = i };
    i->deadline = 0;
    bound_call(a, nanos);
    link_call(a);
    wasm_take_fuel(i, a);
}

void wasm_disarm(backend_instance_t *i, const wasm_around_t *a)
{
    const wasm_around_t *o = a->around;

    unlink_call(i->b, a);
    wasm_give_fuel(i, a);
    while (o && o->i != i)
        o = o->around;
    if (o && !WASM_NO_TIME_BACK)
        wasm_set_deadline(i, o->until);
}

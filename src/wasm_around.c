/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

static wasm_around_t *around(backend_t *b, uint64_t thread)
{
    wasm_around_t *a = b->running;

    while (a && a->thread != thread)
        a = a->next;
    return (a);
}

static void link(backend_instance_t *i, wasm_around_t *a, uint64_t nanos)
{
    backend_t *b = i->b;
    uint64_t own = nanos ? os_get_now() + nanos : 0;

    os_mutex_lock(b->lock);
    a->around = around(b, a->thread);
    a->until = a->around && !WASM_NO_TIME_MIN ? a->around->until : 0;
    if (own && (!a->until || own < a->until))
        a->until = own;
    if (a->until && (i->m->kind & WASM_INTERRUPTIBLE)) {
        a->id = ++b->calls;
        b->active = a->id;
        b->until = a->until;
        b->ticking = i->engine;
    }
    a->next = b->running;
    b->running = a;
    os_mutex_unlock(b->lock);
}

static void unlink(backend_t *b, const wasm_around_t *a)
{
    wasm_around_t **at = &b->running;
    const wasm_around_t *w = a->around;

    os_mutex_lock(b->lock);
    while (*at && *at != a)
        at = &(*at)->next;
    if (*at)
        *at = a->next;
    while (w && !w->id)
        w = w->around;
    w = WASM_NO_WATCH_BACK ? nullptr : w;
    if (a->id && b->active == a->id) {
        b->active = w ? w->id : 0;
        b->until = w ? w->until : b->until;
        b->ticking = w ? w->i->engine : b->ticking;
    }
    os_mutex_unlock(b->lock);
}

void wasm_arm(backend_instance_t *i, wasm_around_t *a)
{
    uint64_t nanos = i->deadline;

    *a = (wasm_around_t){ .i = i, .thread = os_get_thread_id() };
    i->deadline = 0;
    link(i, a, nanos);
    if (a->id)
        os_event_set(i->b->wake);
    wasm_take_fuel(i, a);
    if (i->m->kind & WASM_INTERRUPTIBLE)
        wasm_set_deadline(i, a->until);
}

void wasm_disarm(backend_instance_t *i, const wasm_around_t *a)
{
    const wasm_around_t *o = a->around;

    unlink(i->b, a);
    if (a->id)
        os_event_set(i->b->wake);
    wasm_give_fuel(i, a);
    if (o && (o->i->m->kind & WASM_INTERRUPTIBLE) && !WASM_NO_TIME_BACK)
        wasm_set_deadline(o->i, o->until);
}

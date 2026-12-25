/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

static void read_armed(backend_t *b, wasm_armed_t *armed)
{
    os_mutex_lock(b->lock);
    armed->until = b->until;
    armed->quit = b->quit;
    os_mutex_unlock(b->lock);
}

static bool wait_until(backend_t *b, uint64_t until)
{
    uint64_t now = os_get_now();

    if (now >= until)
        return (true);
    os_event_wait(b->wake, until - now);
    return (false);
}

static void tick(backend_t *b)
{
    uint64_t now = 0;

    os_mutex_lock(b->lock);
    now = os_get_now();
    for (wasm_around_t *a = b->running; a; a = a->next)
        if (a->until <= now || WASM_TICK_ALL) {
            a->rung = true;
            if (!WASM_NO_WATCH)
                wasmtime_engine_increment_epoch(a->i->engine);
        }
    b->retick = now + WASM_RETICK;
    wasm_pick_watch(b, 0);
    os_mutex_unlock(b->lock);
}

void wasm_watch(void *arg)
{
    backend_t *b = arg;
    wasm_armed_t armed;

    read_armed(b, &armed);
    while (!armed.quit) {
        if (!armed.until)
            os_event_wait(b->wake, OS_FOREVER);
        else if (wait_until(b, armed.until))
            tick(b);
        read_armed(b, &armed);
    }
}

int wasm_start_watch(backend_t *b, backend_err_t *err)
{
    int failed;

    b->wake = os_event_create();
    b->lock = os_mutex_create();
    if (b->wake && b->lock)
        b->watchdog = os_thread_start(wasm_watch, b,
            (size_t)b->settings.watchdog_stack);
    if (b->watchdog)
        return (0);
    failed = wasm_fail(err, (WASM_SILENT_EVENT && !b->wake)
        || (WASM_SILENT_MUTEX && b->wake && !b->lock)
        || (WASM_SILENT_THREAD && b->wake && b->lock) ? ""
        : "the operating system gave no event, mutex or thread to the "
        "watchdog", nullptr, nullptr);
    os_event_free(b->wake);
    os_mutex_free(b->lock);
    return (failed);
}

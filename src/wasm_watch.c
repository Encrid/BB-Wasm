/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

void wasm_pick_watch(backend_t *b, uint64_t thread)
{
    const wasm_around_t *best = nullptr;

    b->rung = false;
    for (const wasm_around_t *a = b->running; a; a = a->next) {
        b->rung = b->rung || (a->timed && a->rung);
        if (a->timed && !a->rung && (!best || a->until < best->until)
            && (!WASM_OWN_THREAD || a->thread == thread))
            best = a;
    }
    b->until = best ? best->until : 0;
}

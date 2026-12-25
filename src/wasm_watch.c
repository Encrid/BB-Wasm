/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_inside.h"

void wasm_pick_watch(backend_t *b, uint64_t thread)
{
    uint64_t until = 0;
    uint64_t next = 0;

    for (const wasm_around_t *a = b->running; a; a = a->next) {
        next = a->rung ? b->retick : a->until;
        if ((!until || next < until) && (!a->rung || !WASM_NO_RETICK)
            && (!WASM_OWN_THREAD || a->thread == thread))
            until = next;
    }
    b->until = until;
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "cases.h"

static const char *const TEST_SLICES_PHASES[] = { "act", "walk" };

/*
** Loads a module whose system walk is of BRIDGE_RUN_SPLIT, with the split
** of the digit of the argument, on a pool of 4 threads, and runs one frame.
** A letter after the digit picks the module: s for stacked, d for
** stacked-deeper, else twin-slices.
*/
void test_run_slices(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.phases = TEST_SLICES_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.threads = 4;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:slices@0.1.0", h->arg[1] == 's' ? "stacked"
        : h->arg[1] == 'd' ? "stacked-deeper" : "twin-slices");
    a.cfg.spawns = 16;
    a.cfg.split = (uint8_t)strtol(h->arg, nullptr, 10);
    host_load(h, &a);
    test_run_phases(h, TEST_SLICES_PHASES, 2);
    host_close(h);
}

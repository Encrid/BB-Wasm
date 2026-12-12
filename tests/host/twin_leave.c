/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "cases.h"

static const char *const TEST_LEAVE_PHASES[] = { "act" };

static const char *const TEST_LEAVE_RUN[] = { "act", "act", "act" };

void test_run_leave(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_LEAVE_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 4;
    if (h->arg[0] != '1')
        h->cfg.budget.heap = BRIDGE_NONE;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:leave@0.1.0", "twin-leave");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_LEAVE_RUN, 3);
    host_close(h);
}

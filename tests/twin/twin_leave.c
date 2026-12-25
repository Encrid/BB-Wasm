/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_LEAVE_PHASES[] = { "act" };

static const char *const TEST_LEAVE_RUN[] = { "act", "act", "act" };

void test_run_leave(twin_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_LEAVE_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 4;
    if (h->arg[0] != '1')
        h->cfg.budget.heap = BRIDGE_NONE;
    if (twin_open(h))
        return;
    twin_state(&a, "game:leave@0.1.0", "twin-leave");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    twin_load(h, &a);
    test_run_phases(h, TEST_LEAVE_RUN, 3);
    twin_close(h);
}

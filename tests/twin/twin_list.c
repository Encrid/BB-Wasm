/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_LIST_PHASES[] = { "make", "look" };

static const char *const TEST_LIST_RUN[] = { "make", "look", "make", "look",
    "make", "look" };

void test_run_list(twin_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_LIST_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.heap = h->arg[0] == '1' ? 4096 : BRIDGE_NONE;
    h->cfg.budget.sparse_sets = 4;
    if (twin_open(h))
        return;
    twin_state(&a, "game:list@0.1.0", "twin-list");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    twin_load(h, &a);
    test_run_phases(h, TEST_LIST_RUN, 6);
    twin_close(h);
}

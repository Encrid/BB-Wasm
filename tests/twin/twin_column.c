/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_COLUMN_PHASES[] = { "copy", "look" };

static const char *const TEST_COLUMN_READ[] = { "seen:Spot" };

void test_run_column(twin_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = atoi(h->arg) } };

    h->cfg.phases = TEST_COLUMN_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.sparse_sets = 1;
    if (twin_open(h))
        return;
    twin_state(&a, "game:column@0.1.0", "twin-column");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    a.cfg.read = TEST_COLUMN_READ;
    a.cfg.read_count = 1;
    twin_load(h, &a);
    test_run_phases(h, TEST_COLUMN_PHASES, 2);
    twin_close(h);
}

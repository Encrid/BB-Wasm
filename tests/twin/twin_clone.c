/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_CLONE_PHASES[] = { "act" };

static const char *const TEST_CLONE_RUN[] = { "act", "act", "act" };

void test_run_clone(twin_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_CLONE_PHASES;
    h->cfg.phase_count = 1;
    if (twin_open(h))
        return;
    twin_state(&a, "game:clone@0.1.0", "twin-clone");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    twin_load(h, &a);
    test_run_phases(h, TEST_CLONE_RUN, 3);
    twin_close(h);
}

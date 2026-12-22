/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_KEPT_PHASES[] = { "act", "walk" };

static const char *const TEST_KEPT_RUN[] = { "act", "walk", "act", "walk",
    "act", "walk" };

/*
** Spawns two entities of a toggle, and destroys them at the second frame,
** with probe 0. A table_keep of 4 keeps their table, with 0 rows, for the
** walk of the third frame.
*/
void test_run_kept(twin_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_KEPT_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.table_keep = 4;
    if (twin_open(h))
        return;
    twin_state(&a, "game:kept@0.1.0", "twin-kept");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    twin_load(h, &a);
    test_run_phases(h, TEST_KEPT_RUN, 6);
    twin_close(h);
}

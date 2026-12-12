/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "cases.h"

static const char *const TEST_POST_PHASES[] = { "shoot" };

static const char *const TEST_POST_RUN[] = { "shoot", "shoot", "shoot",
    "shoot" };

void test_run_post(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_POST_PHASES;
    h->cfg.phase_count = 1;
    if (h->arg[0] != '1')
        h->cfg.budget.messages = BRIDGE_NONE;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:post@0.1.0", "twin-post");
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_POST_RUN, 4);
    host_close(h);
}

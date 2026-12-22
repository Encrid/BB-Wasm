/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_STATICS_PHASES[] = { "tick" };

static const char *const TEST_STATICS_RUN[] = { "tick", "tick" };

static const char *const TEST_STATICS_NAMES[2] = {
    "game:statics-a@0.1.0", "game:statics-b@0.1.0"
};

static void statics_load(host_t *h, uint32_t k, int64_t mark)
{
    bridge_artifact_t a;
    bridge_setting_t given = { .key = "mark", .kind = BRIDGE_INT,
        .v = { .i = mark } };

    twin_state(&a, TEST_STATICS_NAMES[k], "twin-statics");
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    host_load(h, &a);
}

/*
** Loads the module one time for each digit of the argument, with the mark
** of that digit, and runs the phase tick 2 times.
*/
void test_run_statics(host_t *h)
{
    uint32_t k = 0;

    h->cfg.phases = TEST_STATICS_PHASES;
    h->cfg.phase_count = 1;
    if (host_open(h))
        return;
    while (k < 2 && h->arg[k]) {
        statics_load(h, k, h->arg[k] - '0');
        k++;
    }
    test_run_phases(h, TEST_STATICS_RUN, 2);
    host_close(h);
}

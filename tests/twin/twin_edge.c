/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "twin_host.h"

static const char *const TEST_EDGE_PHASES[] = { "act" };

static void edge_state(bridge_artifact_t *a, const char *path,
    const bridge_setting_t *probe)
{
    twin_state(a, "game:edge@0.1.0", path);
    a->cfg.spawns = 16;
    a->cfg.settings = probe;
    a->cfg.setting_count = 1;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static void edge_run(host_t *h, uint32_t from, uint32_t to)
{
    while (from < to) {
        from++;
        printf("act %u gives %d\n", from, bridge_run_phase(h->w, "act"));
    }
}

static const bridge_setting_t TEST_EDGE_HOLDER = { .key = "probe",
    .kind = BRIDGE_INT, .v = { .i = 19 } };

static void edge_left(host_t *h)
{
    bridge_budget_t used = {};

    (void)bridge_usage(h->w, &used, nullptr);
    printf("entities %d\n", (int)used.entities);
}

static void edge_holder(host_t *h)
{
    bridge_artifact_t a;

    edge_state(&a, "twin-edge-bee", &TEST_EDGE_HOLDER);
    a.cfg.identity = "game:holder@0.1.0";
    a.cfg.spawns = BRIDGE_NONE;
    host_load(h, &a);
}

static void edge_reload(host_t *h, char how,
    const bridge_setting_t *probe)
{
    bridge_artifact_t a;

    if (how == 'x') {
        edge_left(h);
        printf("unload: %d\n", bridge_unload(h->w, "game:edge@0.1.0"));
        edge_left(h);
    }
    if (how == 'u')
        printf("unload: %d\n", bridge_unload(h->w, "game:edge@0.1.0"));
    if (how != 'r' && how != 'w' && how != 'b')
        return;
    edge_state(&a, how == 'w' ? "twin-edge-was" : how == 'b'
        ? "twin-edge-bee" : "twin-edge", probe);
    printf("reload: %d\n", bridge_reload(h->w, &a, 1));
}

void test_run_edge(host_t *h)
{
    bridge_artifact_t a;
    char *how;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg, &how, 10) } };

    h->cfg.phases = TEST_EDGE_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.references = 64;
    h->cfg.budget.heap = 4096;
    h->cfg.budget.direct_indexed = 1;
    if (*how == 'h')
        h->cfg.abi = BRIDGE_HOST_ABI + 1;
    if (host_open(h))
        return;
    edge_state(&a, "twin-edge", &probe);
    if (*how == 'a')
        a.cfg.abi = BRIDGE_ABI + 1;
    host_load(h, &a);
    if (*how == 'x')
        edge_holder(h);
    edge_run(h, 0, 2);
    edge_reload(h, *how, &probe);
    edge_run(h, 2, 4);
    host_close(h);
}

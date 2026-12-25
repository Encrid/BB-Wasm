/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The world of a twin row: the config, the open, the load and the close.
** Only twin_setup of the adapter of each backend sets the backend.
*/
#include <stdio.h>
#include <string.h>

#include "twin_host.h"

void twin_init(twin_t *h, int argc, char **argv)
{
    bridge_budget_t budget = { .entities = 4096, .tables = 64, .types = 64,
        .systems = 128, .terms = 8, .modules = 8, .persistent = 4096,
        .columns = 1 << 20, .sparse_sets = BRIDGE_NONE,
        .direct_indexed = BRIDGE_NONE, .references = BRIDGE_NONE, .heap = 4096,
        .messages = 1024 };

    *h = (twin_t){ .what = argc > 1 ? argv[1] : "" };
    twin_setup(h);
    h->phases[0] = "update";
    h->phases[1] = "present";
    h->cfg = (bridge_config_t){ .abi = BRIDGE_HOST_ABI, .threads = 1,
        .profile = BRIDGE_FALSE, .validate = BRIDGE_FALSE,
        .track_changes = BRIDGE_FALSE, .observer_passes = 1,
        .stack = 1 << 20, .table_growth = 150, .table_hash_fill = 50,
        .table_retry = 50, .table_keep = 1,
        .failure_gap = (int32_t)BRIDGE_NONE };
    h->cfg.backends = h->backends;
    h->cfg.backend_count = 1;
    h->cfg.phases = h->phases;
    h->cfg.phase_count = 2;
    h->cfg.budget = budget;
}

int twin_run(twin_t *h, const twin_case_t *cases, size_t count)
{
    size_t i = 0;

    while (i < count && strcmp(cases[i].name, h->what))
        i++;
    if (i == count) {
        printf("no case '%s'\n", h->what);
        return (2);
    }
    h->arg = cases[i].arg;
    cases[i].set(h);
    cases[i].run(h);
    return (0);
}

int twin_open(twin_t *h)
{
    h->w = bridge_create(&h->cfg, h->sink, h->ud);
    if (h->w)
        return (0);
    printf("bridge_create refused\nalive\n");
    return (1);
}

void twin_close(twin_t *h)
{
    (void)bridge_destroy(h->w);
    printf("alive\n");
}

void twin_load(twin_t *h, const bridge_artifact_t *a)
{
    const char *ended = bridge_load(h->w, a) ? "not loaded" : "loaded";

    printf("%s: %s\n", a->cfg.identity, ended);
}

void twin_frames(bridge_world_t *w, int count)
{
    for (int i = 0; i < count; i++) {
        (void)bridge_run_phase(w, "update");
        (void)bridge_run_phase(w, "present");
    }
}

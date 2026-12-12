/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static const bridge_setting_t TEST_TWIN[4][3] = {
    { { .key = "step", .kind = BRIDGE_INT, .v = { .i = 3 } },
        { .key = "mark", .kind = BRIDGE_INT, .v = { .i = 7 } },
        { .key = "label", .kind = BRIDGE_STRING, .v = { .s = "hello" } } },
    { { .key = "step", .kind = BRIDGE_INT, .v = { .i = 4 } },
        { .key = "mark", .kind = BRIDGE_INT, .v = { .i = 7 } },
        { .key = "label", .kind = BRIDGE_STRING, .v = { .s = "hello" } } },
    { { .key = "step", .kind = BRIDGE_INT, .v = { .i = 3 } },
        { .key = "mark", .kind = BRIDGE_INT, .v = { .i = 7 } },
        { .key = "label", .kind = BRIDGE_STRING, .v = { .s = "help" } } },
    { { .key = "step", .kind = BRIDGE_INT, .v = { .i = 3 } },
        { .key = "mark", .kind = BRIDGE_INT, .v = { .i = 8 } },
        { .key = "label", .kind = BRIDGE_STRING, .v = { .s = "hello" } } },
};

static const bridge_setting_t TEST_REACH[10][4] = {
    { { .key = "ask", .kind = BRIDGE_STRING, .v = { .s = "game:Spot" } } },
    { { .key = "ask", .kind = BRIDGE_STRING, .v = { .s = "game:None" } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 1 } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 2 } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 4 } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 8 } } },
    { { .key = "mark", .kind = BRIDGE_INT, .v = { .i = 6 } } },
    { { .key = "ticks", .kind = BRIDGE_INT, .v = { .i = 5 } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 18 } } },
    { { .key = "keep", .kind = BRIDGE_INT, .v = { .i = 32 } } },
};

static const char *const TEST_REACH_PHASES[] = {
    "look", "change", "gone", "ask"
};

static const char *const TEST_REACH_RUN[] = {
    "look", "change", "gone", "look", "ask"
};

void test_run_phases(host_t *h, const char *const *phases, uint32_t count)
{
    uint32_t i = 0;

    while (i < count) {
        printf("%s\n", phases[i]);
        if (bridge_run_phase(h->w, phases[i]))
            printf("  refused\n");
        i++;
    }
}

void test_run_twin(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    host_state_wasm(&a, "game:twin@0.1.0", "twin");
    a.cfg.spawns = 8;
    a.cfg.persistent = 64;
    a.cfg.settings = TEST_TWIN[*h->arg - '0'];
    a.cfg.setting_count = 3;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    if (h->arg[1] == 'r')
        printf("reload: %d\n", bridge_reload(h->w, &a, 1));
    host_run_frames_unsaid(h->w, h->arg[1] == 'r');
    host_close(h);
}

void test_run_reach(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.phases = TEST_REACH_PHASES;
    h->cfg.phase_count = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:reach@0.1.0", "twin-reach");
    a.cfg.spawns = 8;
    a.cfg.settings = TEST_REACH[*h->arg - '0'];
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_REACH_RUN, 5);
    host_close(h);
}

static const char *const TEST_CHECK_PHASES[] = { "poke" };

static const char *const TEST_CHECK_RUN[] = { "poke", "poke" };

static const char *const TEST_CHECK_READ[] = { "seen:Spot" };

void test_run_check(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = atoi(h->arg) } };

    h->cfg.phases = TEST_CHECK_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:check@0.1.0", "twin-check");
    a.cfg.spawns = 8;
    a.cfg.persistent = 64;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    a.cfg.read = TEST_CHECK_READ;
    a.cfg.read_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_CHECK_RUN, 2);
    host_close(h);
}

static const char *const TEST_SORT_PHASES[] = { "order" };

void test_run_sort(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t repeat = { .key = "repeat", .kind = BRIDGE_INT,
        .v = { .i = atoi(h->arg) } };

    h->cfg.phases = TEST_SORT_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 1;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:sort@0.1.0", "twin-sort");
    a.cfg.spawns = 8;
    a.cfg.settings = &repeat;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_SORT_PHASES, 1);
    host_close(h);
}

static const char *const TEST_WALK_PHASES[] = { "shape", "walk" };

void test_run_walk(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t mode = { .key = "mode", .kind = BRIDGE_INT,
        .v = { .i = atoi(h->arg) } };

    h->cfg.phases = TEST_WALK_PHASES;
    h->cfg.phase_count = 2;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:walk@0.1.0", "twin-walk");
    a.cfg.spawns = 8;
    a.cfg.settings = &mode;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_WALK_PHASES, 2);
    host_close(h);
}

static const char *const TEST_FIND_PHASES[] = { "look", "look" };

void test_run_lookup(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t far = { .key = "far", .kind = BRIDGE_INT,
        .v = { .i = h->arg[2] - '0' } };
    bridge_setting_t asks[2] = { { .key = "ask", .kind = BRIDGE_INT,
        .v = { .i = h->arg[0] - '0' } }, { .key = "index",
        .kind = BRIDGE_INT, .v = { .i = h->arg[1] - '0' } } };

    h->cfg.phases = TEST_FIND_PHASES;
    h->cfg.phase_count = 1;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:hold@0.1.0", "twin-hold");
    a.cfg.settings = &far;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    host_state_wasm(&a, "game:find@0.1.0", "twin-find");
    a.cfg.settings = asks;
    a.cfg.setting_count = 2;
    host_load(h, &a);
    test_run_phases(h, TEST_FIND_PHASES, 2);
    host_close(h);
}

static const char *const TEST_SCHED_PHASES[] = { "idle", "work" };

void test_run_sched(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t given[3] = { { .key = "idle", .kind = BRIDGE_INT,
        .v = { .i = h->arg[0] - '0' } }, { .key = "run", .kind = BRIDGE_INT,
        .v = { .i = h->arg[1] - '0' } }, { .key = "mark",
        .kind = BRIDGE_INT, .v = { .i = h->arg[2] - '0' } } };

    h->cfg.phases = TEST_SCHED_PHASES;
    h->cfg.phase_count = 2;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:sched@0.1.0", "twin-sched");
    a.cfg.spawns = 8;
    a.cfg.settings = given;
    a.cfg.setting_count = 3;
    host_load(h, &a);
    test_run_phases(h, TEST_SCHED_PHASES, 2);
    host_close(h);
}

static const char *const TEST_QUERY_PHASES[] = { "grow", "look" };

static const char *const TEST_QUERY_RUN[] = { "grow", "look", "grow", "look",
    "grow", "look" };

void test_run_query(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = h->arg[1] - '0' } };

    h->cfg.phases = TEST_QUERY_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.sparse_sets = 2;
    h->cfg.track_changes = (enum bridge_flag)(h->arg[0] - '0');
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:query@0.1.0", "twin-query");
    a.cfg.spawns = 8;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_QUERY_RUN, 6);
    host_close(h);
}

static const char *const TEST_REF_PHASES[] = { "make", "look" };

static const char *const TEST_REF_RUN[] = { "make", "look", "make", "look",
    "make", "look", "make" };

void test_run_ref(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg + 1, nullptr, 10) } };

    h->cfg.phases = TEST_REF_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.references = h->arg[0] == '1' ? 64 : BRIDGE_NONE;
    if (host_open(h))
        return;
    host_state_wasm(&a, "game:ref@0.1.0", "twin-ref");
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_REF_RUN, 7);
    host_close(h);
}

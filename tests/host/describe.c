/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static void state_kinds(bridge_artifact_t *a, const char *identity,
    const char *file)
{
    host_state_wasm(a, identity, file);
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static void load_world(host_t *h, const char *world)
{
    bridge_artifact_t a;

    if (strncmp(world, "alone", 5)) {
        state_kinds(&a, "kind:one@0.1.0", !strncmp(world, "light", 5)
            ? "wkinds-light" : !strncmp(world, "blue", 4) ? "wkinds-blue"
            : "wkinds");
        host_load(h, &a);
    }
    if (!strncmp(world, "two", 3)) {
        state_kinds(&a, "kind:two@0.1.0", "wkinds");
        host_load(h, &a);
    }
    if (!strncmp(world, "other", 5)) {
        state_kinds(&a, "other:two@0.1.0", "wkinds-other");
        host_load(h, &a);
    }
}

static void change_world(host_t *h, const char *world)
{
    bridge_artifact_t a;

    if (!strncmp(world, "two", 3) || !strncmp(world, "other", 5))
        host_unload(h, "kind:one@0.1.0");
    if (!strncmp(world, "reload", 6) || !strncmp(world, "wide", 4)) {
        state_kinds(&a, "kind:one@0.2.0", *world == 'w' ? "wkinds-wide"
            : "wkinds");
        host_reload(h, &a);
    }
}

void test_describe(host_t *h)
{
    const char *file = strchr(h->arg, ' ');
    bridge_artifact_t a;

    if (!file || host_open(h))
        return;
    load_world(h, h->arg);
    host_state_wasm(&a, "look:look@0.1.0", file + 1);
    host_load(h, &a);
    host_run_frames(h, 1);
    change_world(h, h->arg);
    host_run_frames(h, 1);
    host_close(h);
}

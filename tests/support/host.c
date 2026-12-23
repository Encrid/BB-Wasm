/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

static const bridge_setting_t HOST_WASM[HOST_SETTINGS] = {
    { .key = "reservation", .kind = BRIDGE_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BRIDGE_INT, .v = { .i = 32 << 20 } },
    { .key = "max_wasm_stack", .kind = BRIDGE_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BRIDGE_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BRIDGE_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BRIDGE_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BRIDGE_BOOL, .v = { .b = false } }
};

static const char HOST_NO_REASON[] = "@noreason";
static char HOST_WHAT[256];

static const char *host_library(const char *what, const char **library)
{
    constexpr size_t cut = sizeof(HOST_NO_REASON) - 1;
    size_t n = strlen(what);

    *library = BACKEND_PATH;
    if (n <= cut || n - cut >= sizeof(HOST_WHAT)
        || strcmp(what + n - cut, HOST_NO_REASON))
        return (what);
    memcpy(HOST_WHAT, what, n - cut);
    HOST_WHAT[n - cut] = 0;
    *library = BACKEND_NO_REASON_PATH;
    return (HOST_WHAT);
}

void host_init(host_t *h, int argc, char **argv)
{
    const char *library;
    bridge_budget_t budget = { .entities = 4096, .tables = 64, .types = 64,
        .systems = 128, .terms = 8, .modules = 8, .persistent = 4096,
        .columns = 1 << 20, .sparse_sets = BRIDGE_NONE,
        .direct_indexed = BRIDGE_NONE, .references = BRIDGE_NONE, .heap = 4096,
        .messages = 1024 };

    *h = (host_t){ .what = host_library(argc > 1 ? argv[1] : "", &library) };
    memcpy(h->settings, HOST_WASM, sizeof(HOST_WASM));
    h->backends[0] = (bridge_backend_t){ "wasm", library, h->settings,
        HOST_SETTINGS };
    h->phases[0] = "update";
    h->phases[1] = "present";
    h->cfg = (bridge_config_t){ .abi = BRIDGE_HOST_ABI, .threads = 1,
        .profile = BRIDGE_FALSE, .validate = BRIDGE_FALSE,
        .track_changes = BRIDGE_FALSE, .observer_passes = 1,
        .stack = 1 << 20, .table_growth = 150, .table_hash_fill = 50,
        .table_retry = 50, .table_keep = 1 };
    h->cfg.backends = h->backends;
    h->cfg.backend_count = 1;
    h->cfg.phases = h->phases;
    h->cfg.phase_count = 2;
    h->cfg.budget = budget;
}

int host_run(host_t *h, const host_case_t *cases, size_t count)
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

int host_open(host_t *h)
{
    h->w = bridge_create(&h->cfg, h->sink, h->ud);
    if (h->w)
        return (0);
    printf("bridge_create refused\nalive\n");
    return (1);
}

void host_close(host_t *h)
{
    (void)bridge_destroy(h->w);
    printf("alive\n");
}

void host_open_only(host_t *h)
{
    if (!host_open(h))
        host_close(h);
}

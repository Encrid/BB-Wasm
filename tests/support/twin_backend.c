/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The adapter of the twin suite to BB-Wasm: the backend and its settings, the
** state of a module, the text of a fault, and the backend with the row check
** cut. The rest of the suite is the same bytes in BB-Native.
*/
#include <string.h>

#include "host.h"
#include "twin_host.h"

static const bridge_setting_t TWIN_WASM[] = {
    { .key = "reservation", .kind = BRIDGE_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BRIDGE_INT, .v = { .i = 32 << 20 } },
    { .key = "max_wasm_stack", .kind = BRIDGE_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BRIDGE_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BRIDGE_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BRIDGE_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BRIDGE_BOOL, .v = { .b = false } }
};

static_assert(sizeof(TWIN_WASM) / sizeof(*TWIN_WASM) <= TWIN_SETTINGS);

void twin_setup(twin_t *h)
{
    memcpy(h->settings, TWIN_WASM, sizeof(TWIN_WASM));
    h->backends[0] = (bridge_backend_t){ "wasm", BACKEND_PATH, h->settings,
        sizeof(TWIN_WASM) / sizeof(*TWIN_WASM) };
}

void twin_state(bridge_artifact_t *a, const char *identity, const char *name)
{
    host_state_wasm(a, identity, name);
}

void twin_backend(twin_t *h, bool cut)
{
    h->backends[0].library = cut ? BACKEND_ROWCUT_PATH : BACKEND_PATH;
}

const char *twin_fault(void)
{
    return ("trapped: ");
}

void twin_free(void)
{
    host_free_modules();
}

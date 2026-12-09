/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static const bridge_value_t TEST_TYPES[2] = { { .s = "kind:body_t" },
    { .s = "kind:team_t" } };

static const bridge_value_t TEST_INTS[1] = { { .i = 4 } };

static const bridge_setting_list_t TEST_LISTS[3] = {
    { .item = BRIDGE_STRING, .count = 2, .items = TEST_TYPES },
    { .item = BRIDGE_INT, .count = 1, .items = TEST_INTS },
    {}
};

static const bridge_setting_t TEST_GIVEN[8] = {
    { .key = "count", .kind = BRIDGE_INT, .v = { .i = -7 } },
    { .key = "ratio", .kind = BRIDGE_FLOAT, .v = { .f = 0.25 } },
    { .key = "on", .kind = BRIDGE_BOOL, .v = { .b = true } },
    { .key = "name", .kind = BRIDGE_STRING, .v = { .s = "hello" } },
    { .key = "", .kind = BRIDGE_INT, .v = { .i = 9 } },
    { .key = "types", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[0] } },
    { .key = "ints", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[1] } },
    { .key = "empty", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[2] } }
};

static uint32_t pick_count(const char *how)
{
    if (!strncmp(how, "empty", 5))
        return (8);
    if (!strncmp(how, "ints", 4))
        return (7);
    if (!strncmp(how, "every", 5))
        return (6);
    if (!strncmp(how, "name", 4))
        return (4);
    if (!strncmp(how, "on", 2))
        return (3);
    return (0);
}

void test_give_settings(host_t *h)
{
    const char *file = strchr(h->arg, ' ');
    bridge_artifact_t a;

    if (!file || host_open(h))
        return;
    host_state_wasm(&a, "give:given@0.1.0", file + 1);
    a.cfg.settings = TEST_GIVEN;
    a.cfg.setting_count = pick_count(h->arg);
    host_load(h, &a);
    host_run_frames(h, 1);
    host_close(h);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const bridge_setting_t TEST_SETTING[1] = {
    { "cache", BRIDGE_STRING, {}, { .s = "somewhere" } }
};

static const test_edit_t TEST_BACKEND_EDITS[] = {
    { "watchdog_stack=huge", offsetof(host_t, settings[HOST_WATCHDOG].v.i),
        8, 1ll << 60 }
};

void test_hand_setting(host_t *h)
{
    h->backends[0].settings = TEST_SETTING;
    h->backends[0].setting_count = (uint32_t)strtol(h->arg, nullptr, 10);
    host_open_only(h);
}

void test_edit_backend(host_t *h)
{
    const test_edit_t *e = test_find_edit(TEST_BACKEND_EDITS, h->arg);

    test_put_key((char *)h + e->at, e->size, e->value);
    if (host_open(h))
        return;
    test_load_small(h, "ok");
    host_close(h);
}

void test_set_and_load_timed(host_t *h, int64_t init_timeout)
{
    const char *value = strchr(h->arg, '=') + 1;
    char identity[64];
    bridge_artifact_t a;
    uint32_t k = 0;

    while (strncmp(h->settings[k].key, h->arg, (size_t)(value - 1 - h->arg)))
        k++;
    h->settings[k].v.i = atoll(value);
    if (host_open(h))
        return;
    test_state_small(&a, identity, strchr(value, ' ') + 1);
    a.cfg.memory_limit = BRIDGE_NO_LIMIT;
    a.cfg.init_timeout = init_timeout;
    host_load(h, &a);
    host_close(h);
}

void test_set_and_load(host_t *h)
{
    test_set_and_load_timed(h, TEST_DEADLINE);
}

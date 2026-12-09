/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "wasm_idle.h"

#ifndef ROOM
    #define ROOM 512
#endif

#define WGIVEN_FIND(c, key) bridge_find_given(c, key, sizeof(key) - 1)

static uint64_t bytes[64];

static uint32_t same(const bridge_given_copy_t *c,
    const bridge_given_value_t *v, const char *text, uint32_t len)
{
    const char *got = bridge_get_given_at(c, v->text.at);
    uint32_t i = 0;

    if (v->text.len != len)
        return (0);
    while (i < len && got[i] == text[i])
        i++;
    return (i == len);
}

static void tell_list(const bridge_given_copy_t *c)
{
    const bridge_given_t *g = WGIVEN_FIND(c, "types");
    const bridge_given_value_t *items;

    if (!g) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "types", 0, 0);
        return;
    }
    items = bridge_get_given_at(c, g->v.list.at);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "types", g->kind, g->item);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "items", g->v.list.count,
        same(c, &items[0], "kind:body_t", 11)
        + same(c, &items[1], "kind:team_t", 11));
}

static void tell_values(const bridge_given_copy_t *c)
{
    const bridge_given_t *count = WGIVEN_FIND(c, "count");
    const bridge_given_t *ratio = WGIVEN_FIND(c, "ratio");
    const bridge_given_t *on = WGIVEN_FIND(c, "on");
    const bridge_given_t *name = WGIVEN_FIND(c, "name");

    BRIDGE_LOG(BRIDGE_LOG_INFO, "count", count ? count->kind : 0,
        count ? (uint32_t)count->v.i : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "ratio", ratio ? ratio->kind : 0,
        ratio ? (uint32_t)(ratio->v.f * 100.0) : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "on", on ? on->kind : 0,
        on ? (uint32_t)on->v.b : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "name", name ? name->kind : 0,
        name ? same(c, &name->v, "hello", 5) : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nope", WGIVEN_FIND(c, "nope") != nullptr,
        WGIVEN_FIND(c, "") != nullptr);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_given_copy_t c = { bytes, ROOM, 0, 0 };
    uint32_t size = bridge_copy_given(&c);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "given", size, c.count);
    tell_list(&c);
    tell_values(&c);
    BRIDGE_ADD_SYSTEM("after", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(after) int after(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "after", BRIDGE_HEADER(settings),
        BRIDGE_HEADER(setting_count));
    return (0);
}

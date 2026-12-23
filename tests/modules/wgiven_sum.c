/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "wasm_idle.h"

/*
** Copies the given settings, and says their count and 1 sum of them, so that
** the rule of tests/rules/given_rule.c can compare the copy to the source. It
** also says what a copy into a room 1 byte short copied, and how many of the
** settings bridge_find_given finds by their keys.
*/

static uint64_t bytes[512];

static uint32_t mix(uint32_t h, const void *p, uint32_t len)
{
    const uint8_t *b = p;

    for (uint32_t i = 0; i < len; i++)
        h = (h ^ b[i]) * 16777619u;
    return (h);
}

static uint32_t mix_text(const bridge_given_copy_t *c, uint32_t h,
    const bridge_given_value_t *v)
{
    h = mix(h, &v->text.len, 4);
    return (mix(h, bridge_get_given_at(c, v->text.at), v->text.len));
}

static uint32_t mix_one(const bridge_given_copy_t *c, uint32_t h,
    const bridge_given_t *g)
{
    const bridge_given_value_t *items;

    h = mix(h, bridge_get_given_at(c, g->key), g->key_len);
    h = mix(h, &g->kind, 4);
    if (g->kind == BRIDGE_GIVEN_TEXT)
        return (mix_text(c, h, &g->v));
    if (g->kind != BRIDGE_GIVEN_LIST)
        return (mix(h, &g->v, 8));
    h = mix(h, &g->item, 4);
    h = mix(h, &g->v.list.count, 4);
    if (!g->v.list.count)
        return (h);
    items = bridge_get_given_at(c, g->v.list.at);
    for (uint32_t i = 0; i < g->v.list.count; i++)
        h = g->item == BRIDGE_GIVEN_TEXT ? mix_text(c, h, &items[i])
            : mix(h, &items[i], 8);
    return (h);
}

/* The count of the settings that bridge_find_given finds at their own place. */
static uint32_t count_found(const bridge_given_copy_t *c)
{
    const bridge_given_t *list = c->to;
    uint32_t found = 0;

    for (uint32_t i = 0; i < c->count; i++) {
        if (bridge_find_given(c, bridge_get_given_at(c, list[i].key),
            list[i].key_len) == &list[i])
            found++;
    }
    return (found);
}

/*
** A copy into no room gives the size. Then a copy into 1 byte less must copy
** nothing, and a copy into the size must copy each setting.
*/
BRIDGE_EXPORT(init) int init(void)
{
    bridge_given_copy_t c = { bytes, 0, 0, 0 };
    const bridge_given_t *list = c.to;
    uint32_t h = 2166136261u;
    uint32_t size = bridge_copy_given(&c);
    uint32_t room = size <= sizeof(bytes) ? size : 0;

    if (room) {
        c.room = room - 1u;
        (void)bridge_copy_given(&c);
        BRIDGE_LOG(BRIDGE_LOG_INFO, "short", c.count, size);
    }
    c.room = room;
    (void)bridge_copy_given(&c);
    for (uint32_t i = 0; i < c.count; i++)
        h = mix_one(&c, h, &list[i]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "found", count_found(&c), c.count);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sum", c.count, h);
    return (0);
}

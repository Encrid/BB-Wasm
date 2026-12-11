/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static int64_t ask;
static int64_t at_index;

static int64_t get_int(const bridge_given_t *g, int64_t otherwise)
{
    if (!g || g->kind != BRIDGE_GIVEN_INT)
        return (otherwise);
    return (g->v.i);
}

static uint32_t find_asked(void)
{
    if (ask)
        return (BRIDGE_FIND("game:None"));
    return (BRIDGE_FIND("game:Spot"));
}

BRIDGE_FUNC(look)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "late", BRIDGE_FIND("game:Far"), 0);
    return (0);
}

static void find_all(void)
{
    bridge_term_t one[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    uint32_t first = find_asked();

    BRIDGE_LOG(BRIDGE_LOG_INFO, "by name", first, find_asked());
    BRIDGE_LOG(BRIDGE_LOG_INFO, "by index",
        BRIDGE_FIND_INDEX((uint32_t)at_index), BRIDGE_FIND("game:Spot"));
    one[0].slot = BRIDGE_FIND("game:Spot");
    (void)BRIDGE_ADD_SYSTEM("look", "look", one, 1, nullptr, 0, nullptr, 0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };

    BRIDGE_COPY_GIVEN(&c);
    ask = get_int(BRIDGE_FIND_GIVEN(&c, "ask"), 0);
    at_index = get_int(BRIDGE_FIND_GIVEN(&c, "index"), 0);
    find_all();
    return (0);
}

BRIDGE_FUNC(reload)
{
    find_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

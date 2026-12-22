/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static uint32_t ticks;
static int64_t mark;

BRIDGE_FUNC(tick)
{
    ticks++;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "ticks", ticks, (uint32_t)mark);
    return (0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "mark");
    mark = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    ticks = 0;
    (void)BRIDGE_ADD_SYSTEM("tick", "tick", nullptr, 0, nullptr, 0, nullptr,
        0);
    return (0);
}

BRIDGE_FUNC(reload)
{
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static int64_t far = 1;

static void declare_all(void)
{
    (void)BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    if (far)
        (void)BRIDGE_COMPONENT("game:Far", marked_t, BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "far");
    far = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 1;
    declare_all();
    return (0);
}

BRIDGE_FUNC(reload)
{
    declare_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

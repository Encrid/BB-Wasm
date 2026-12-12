/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

enum { STAMP, PREFAB, KINDS };

static uint32_t slot[KINDS];
static uint32_t frame;
static int64_t probe;
static uint64_t source;
static uint64_t copy;

static void declare_all(void)
{
    slot[STAMP] = probe == 1
        ? BRIDGE_COMPONENT_NO_COPY("game:Stamp", marked_t, BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_COMPONENT("game:Stamp", marked_t, BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[PREFAB] = probe == 2
        ? BRIDGE_DECLARE_TAG("game:Prefab", BRIDGE_DELETE, BRIDGE_TABLE,
            BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_DECLARE_TAG_NO_COPY("game:Prefab", BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    frame++;
    if (frame == 1) {
        source = BRIDGE_SPAWN();
        BRIDGE_ATTACH(source, slot[STAMP], v);
        BRIDGE_ATTACH_ZEROED(source, slot[PREFAB]);
    }
    if (frame == 2)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", frame,
            BRIDGE_CLONE(&source, &copy, 1));
    if (frame == 3) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "copy and source have stamp",
            BRIDGE_HAS(slot[STAMP], copy), BRIDGE_HAS(slot[STAMP], source));
        BRIDGE_LOG(BRIDGE_LOG_INFO, "copy and source have prefab",
            BRIDGE_HAS(slot[PREFAB], copy), BRIDGE_HAS(slot[PREFAB], source));
    }
    return (0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
    declare_all();
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, slot, KINDS, nullptr,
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

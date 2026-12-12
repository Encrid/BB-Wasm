/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define HELD_FIELDS { uint32_t hp; uint32_t who; }
    #define PACK_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(held_t, HELD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(held_t, HELD_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(pack_t, PACK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pack_t, PACK_FIELDS);

BRIDGE_MODULE;

static const uint32_t THREE[3] = { 4, 5, 6 };
static const bridge_term_t PAST[1] = {{ 99, BRIDGE_READ, BRIDGE_AND, 0 }};
static bridge_term_t terms[3] = {{ 0, BRIDGE_READ, BRIDGE_NOT, 0 },
    { 0, BRIDGE_READ, BRIDGE_AND, 0 },
    { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
static uint32_t held;
static uint32_t pack;
static uint32_t ghost;
static uint32_t watcher;
static uint32_t frame;
static int64_t probe;
static uint64_t ids[3];

static void probe_trigger(uint32_t i)
{
    if (probe == 1)
        (void)BRIDGE_REMOVED_HAS(watcher, i, terms, 3, 3);
    if (probe == 2)
        (void)BRIDGE_REMOVED_GET(uint32_t, watcher, i, terms, 3, 1);
    if (probe == 4)
        (void)BRIDGE_REMOVED_GET(held_t, watcher, i, PAST, 1, 0);
}

static void say_trigger(uint32_t i)
{
    held_t h = BRIDGE_REMOVED_GET(held_t, watcher, i, terms, 3, 1);
    pack_t p = BRIDGE_REMOVED_GET(pack_t, watcher, i, terms, 3, 2);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "gone has",
        BRIDGE_REMOVED_HAS(watcher, i, terms, 3, 1)
        + 2u * BRIDGE_REMOVED_HAS(watcher, i, terms, 3, 2),
        BRIDGE_REMOVED_HAS(watcher, i, terms, 3, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "gone held", h.hp, h.who);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "gone pack", p.items.head.count,
        p.items.head.at);
    probe_trigger(i);
}

BRIDGE_FUNC(gone)
{
    for (uint32_t i = 0; i < BRIDGE_TRIGGERS(watcher); i++) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "events", BRIDGE_TRIGGER_EVENTS(watcher,
            i), BRIDGE_TRIGGER_REMOVED(watcher, i));
        if (probe == 3 && !BRIDGE_TRIGGER_REMOVED(watcher, i))
            (void)BRIDGE_REMOVED_HAS(watcher, i, terms, 3, 1);
        if (BRIDGE_TRIGGER_REMOVED(watcher, i))
            say_trigger(i);
    }
    return (0);
}

static void make(void)
{
    pack_t p = {};

    BRIDGE_LIST_PUT(p.items, THREE, 3);
    for (uint32_t i = 0; i < 3; i++) {
        ids[i] = BRIDGE_SPAWN();
        BRIDGE_ATTACH(ids[i], held, ((held_t){ 10 * (i + 1)
            + (probe == 21 + i), i }));
    }
    BRIDGE_ATTACH(ids[0], pack, p);
}

BRIDGE_FUNC(act)
{
    frame++;
    if (frame == 1)
        make();
    if (frame == 2) {
        BRIDGE_DETACH(ids[0], held);
        BRIDGE_DESTROY(ids[1]);
        BRIDGE_ATTACH_ZEROED(ids[2], ghost);
    }
    return (0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    uint32_t changed[3];

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
    held = BRIDGE_COMPONENT("game:Held", held_t, BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    pack = BRIDGE_COMPONENT("game:Pack", pack_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    ghost = BRIDGE_DECLARE_TAG("game:Ghost", BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    changed[0] = held;
    changed[1] = pack;
    changed[2] = ghost;
    terms[0].slot = ghost;
    terms[1].slot = held;
    terms[2].slot = pack;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, changed, 3, nullptr, 0);
    watcher = BRIDGE_OBSERVER("gone", probe == 20 ? BRIDGE_ON_LEAVE
        : BRIDGE_ON_ENTER | BRIDGE_ON_LEAVE,
        terms, 3, nullptr, 0, nullptr, 0);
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

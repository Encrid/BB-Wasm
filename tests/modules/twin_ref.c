/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define LINK_FIELDS \
        { bridge_ref_clear_t owner; bridge_ref_cascade_t parent; }

    #define KEEP_FIELDS { bridge_ref_keep_t who; }
    #define HELD_FIELDS { bridge_ref_clear_t who; }

BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(held_t, HELD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(held_t, HELD_FIELDS);

BRIDGE_MODULE;

enum { LINK, PLAYER, MARK, KEEP, KINDS };
enum { P0, P1, H0, H1, H2, C0, C1, IDS };

static uint32_t slot[KINDS];
static uint32_t query[3];
static uint32_t frame;
static int64_t probe;
static uint64_t id[IDS];
static uint64_t keeper;

static uint32_t count_listed(uint32_t q)
{
    uint32_t mask = 0;
    uint64_t e;

    for (uint32_t i = 0; i < BRIDGE_SPANS(q); i++) {
        e = BRIDGE_LISTED(q, i);
        for (uint32_t k = 0; k < IDS; k++)
            mask |= (uint32_t)(id[k] == e) << k;
    }
    return (mask);
}

static uint32_t count_holders(uint64_t target, uint32_t size)
{
    uint64_t room[4];
    bridge_holders_ask_t a = { slot[LINK], target, room,
        probe == 1 ? UINT32_MAX : size };

    return (BRIDGE_HOLDERS(&a));
}

static uint64_t get_owner(uint64_t e)
{
    uint64_t at = BRIDGE_LOCATION(e);

    return (BRIDGE_GET(link_t, owner, slot[LINK], BRIDGE_LOCATION_TABLE(at),
        BRIDGE_LOCATION_ROW(at)));
}

static void make_first(void)
{
    marked_t v = { 1 };
    link_t l = { 0, 0 };
    keep_t k = { 0 };

    for (uint32_t k = P0; k <= H2; k++) {
        id[k] = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id[k], slot[MARK], v);
    }
    BRIDGE_ATTACH(id[probe == 21 ? P1 : P0], slot[PLAYER], v);
    l.owner = id[P0];
    BRIDGE_ATTACH(id[H0], slot[LINK], l);
    l.owner = id[probe == 22 ? P0 : P1];
    BRIDGE_ATTACH(id[H1], slot[LINK], l);
    l = (link_t){ 0, id[P1] };
    BRIDGE_ATTACH(id[H2], slot[LINK], l);
    keeper = BRIDGE_SPAWN();
    k.who = id[H2];
    BRIDGE_ATTACH(keeper, slot[KEEP], k);
}

BRIDGE_FUNC(make)
{
    uint64_t from[2];
    uint64_t none[1] = { probe == 23 ? id[H1] : 0 };

    frame++;
    if (frame == 1)
        make_first();
    from[0] = id[P0];
    from[1] = id[H0];
    if (frame == 2)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", frame,
            BRIDGE_CLONE(probe == 25 ? &from[1] : from, &id[C0],
            probe == 2 ? 1u << 29 : probe == 25 ? 1 : 2));
    if (frame == 4)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned the id 0", frame,
            BRIDGE_CLONE(none, from, 1));
    if (frame == 3) {
        if (probe != 24)
            BRIDGE_DESTROY(id[P0]);
        BRIDGE_DESTROY(id[P1]);
    }
    return (0);
}

BRIDGE_FUNC(has)
{
    if (probe == 3)
        (void)BRIDGE_LISTED(query[0], BRIDGE_SPANS(query[0]));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "has", frame, count_listed(query[0]));
    return (0);
}

BRIDGE_FUNC(parented)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "parent", frame, count_listed(query[2]));
    return (0);
}

BRIDGE_FUNC(kept)
{
    uint64_t at = BRIDGE_LOCATION(keeper);
    uint64_t who = BRIDGE_GET(keep_t, who, slot[KEEP],
        BRIDGE_LOCATION_TABLE(at), BRIDGE_LOCATION_ROW(at));

    BRIDGE_LOG(BRIDGE_LOG_INFO, "keep names h2, h2 alive", who == id[H2],
        BRIDGE_IS_ALIVE(id[H2]));
    return (0);
}

BRIDGE_FUNC(lacks)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "lacks", frame, count_listed(query[1]));
    return (0);
}

BRIDGE_FUNC(look)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders of p0", frame,
        count_holders(id[P0], 32));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders of p1", frame,
        count_holders(id[P1], 32));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders of p1 in no room", frame,
        count_holders(id[P1], 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders of c0", frame,
        frame > 1 ? count_holders(id[C0], 32) : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c1 owner is c0", frame, frame > 1
        && BRIDGE_IS_ALIVE(id[C1])
        && get_owner(id[C1]) == id[C0]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h0 owner h2 alive", frame > 2
        ? (uint32_t)get_owner(id[H0]) : 9,
        BRIDGE_IS_ALIVE(id[H2]));
    return (0);
}

static void add_all(void)
{
    bridge_term_t t[2] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_TARGET_AND, 0 }};

    (void)BRIDGE_ADD_SYSTEM("make", "make", nullptr, 0, slot, KINDS,
        nullptr, 0);
    t[0].slot = slot[LINK];
    t[1].slot = slot[PLAYER];
    query[0] = BRIDGE_ADD_SYSTEM("has", "look", t, 2, nullptr, 0,
        nullptr, 0);
    t[1].oper = BRIDGE_TARGET_NOT;
    query[1] = BRIDGE_ADD_SYSTEM("lacks", "look", t, 2, nullptr, 0,
        nullptr, 0);
    t[1] = (bridge_term_t){ slot[MARK], BRIDGE_READ, BRIDGE_TARGET_AND,
        probe == 4 ? 0 : 1 };
    query[2] = BRIDGE_ADD_SYSTEM("parented", "look", t, 2, nullptr, 0,
        nullptr, 0);
    t[0].slot = slot[MARK];
    t[1] = (bridge_term_t){ slot[LINK], BRIDGE_READ, BRIDGE_OPTIONAL, 0 };
    (void)BRIDGE_ADD_SYSTEM("look", "look", t, 2, nullptr, 0, nullptr, 0);
    t[0].slot = slot[KEEP];
    (void)BRIDGE_ADD_SYSTEM("kept", "look", t, 1, nullptr, 0, nullptr, 0);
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
    slot[LINK] = BRIDGE_COMPONENT("game:Link", link_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[PLAYER] = BRIDGE_COMPONENT("game:Player", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[MARK] = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[KEEP] = probe == 5
        ? BRIDGE_COMPONENT("game:Keep", held_t, BRIDGE_DELETE, BRIDGE_TABLE,
            BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_COMPONENT("game:Keep", keep_t, BRIDGE_DELETE, BRIDGE_TABLE,
            BRIDGE_ON_DESTROY_REMOVE);
    add_all();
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

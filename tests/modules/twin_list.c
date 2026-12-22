/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define PAIR_FIELDS { int32_t x; int32_t y; }
    #define BAG_FIELDS { BRIDGE_LIST(uint32_t, 2) items; \
        BRIDGE_LIST(pair_t, 1) pairs; bridge_text_t name; }
    #define TAGS_FIELDS { BRIDGE_LIST(uint32_t, 1) tags; }
    #define PLAIN_FIELDS { uint32_t a; uint32_t b; }

BRIDGE_SCHEMA_STRUCT_TYPE(pair_t, PAIR_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pair_t, PAIR_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(bag_t, BAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(bag_t, BAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(tags_t, TAGS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(tags_t, TAGS_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(plain_t, PLAIN_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(plain_t, PLAIN_FIELDS);

typedef struct {
    uint32_t pad[2];
    BRIDGE_LIST(uint32_t, 1) l;
} inside_t;

BRIDGE_MODULE;

enum { BAG, TAGS, PLAIN, HOLD, KINDS };

static const uint32_t FIVE[5] = { 1, 2, 3, 4, 5 };
static uint32_t slot[KINDS];
static uint32_t query;
static uint32_t frame;
static int64_t probe;
static uint64_t id[2];

static void make_first(void)
{
    bag_t a = {};
    bag_t b = {};
    tags_t t = { { { 0, 1 }, { probe == 25 ? 43u : 42u } } };
    plain_t p = {};
    tags_t h = { { { 0, 1 }, { probe == 26 ? 12u : 11u } } };

    a.items.head.count = 2;
    a.items.items[0] = probe == 20 ? 8 : 7;
    a.items.items[1] = 9;
    a.pairs.head.count = 1;
    a.pairs.items[0] = (pair_t){ 3, probe == 21 ? 5 : 4 };
    BRIDGE_TEXT_PUT(a.name, probe == 27 ? "ac" : "ab", 2);
    BRIDGE_LIST_PUT(b.items, FIVE, probe == 2 ? 1u << 30 : 5);
    id[0] = BRIDGE_SPAWN();
    id[1] = BRIDGE_SPAWN();
    BRIDGE_ATTACH(id[0], slot[BAG], a);
    BRIDGE_ATTACH(id[1], slot[BAG], b);
    BRIDGE_ATTACH(id[0], slot[TAGS], t);
    BRIDGE_ATTACH(id[0], slot[PLAIN], p);
    BRIDGE_ATTACH(0, slot[HOLD], h);
}

#if defined(BRIDGE_MODULE_NATIVE)

static uint32_t heap_low(void)
{
    return (bridge_native_get_header(BRIDGE_NATIVE_SELF)->heap_lo);
}

static uint32_t list_record(void)
{
    const bridge_header_t *h = bridge_native_get_header(BRIDGE_NATIVE_SELF);

    return (bridge_native_get_own(BRIDGE_NATIVE_SELF, h->lists, slot[BAG]));
}

/*
** Writes 8 into the list cell of the second entity through the pointer to
** the shared memory, past each check: only a native module holds one.
*/
static void raw_scribble(void)
{
    uint32_t record = list_record();
    uint32_t cell = bridge_native_get_shared(BRIDGE_NATIVE_SELF, record, 1)
        + 8u * (uint32_t)id[1] * bridge_native_get_shared(BRIDGE_NATIVE_SELF,
        record, 0);

    ((uint32_t *)(BRIDGE_NATIVE_SELF->shared_base + cell))[0] = 8;
}

#else

static uint32_t heap_low(void)
{
    return (BRIDGE_HEADER(heap_lo));
}

static uint32_t list_record(void)
{
    return (acc_get_own_32(BRIDGE_HEADER(lists) + 4 * slot[BAG]));
}

/* A wasm module holds no pointer to the shared memory, so it cannot scribble. */
static void raw_scribble(void)
{
}

#endif

static void scribble_cell(void)
{
    uint32_t at = 8;

    BRIDGE_COPY_TO_SHARED(heap_low(), &at, sizeof(at));
}

static void write_cell(void)
{
    uint32_t at = 8;

    BRIDGE_COPY_TO_SHARED(list_record() + 4, &at, sizeof(at));
}

static void probe_in_place(uint32_t table, uint32_t row)
{
    if (probe == 1)
        (void)BRIDGE_LIST_GET(bag_t, items, slot[BAG], table, row, 6);
    if (probe == 4)
        (void)BRIDGE_LIST_COUNT(bag_t, items, slot[PLAIN], table, row);
    if (probe == 5)
        (void)BRIDGE_LIST_COUNT(inside_t, l, slot[BAG], table, row);
    if (probe == 6)
        scribble_cell();
    if (probe == 7)
        write_cell();
    if (probe == 30)
        raw_scribble();
}

static void write_in_place(void)
{
    uint64_t at = BRIDGE_LOCATION(id[0]);
    uint32_t table = BRIDGE_LOCATION_TABLE(at);
    uint32_t row = BRIDGE_LOCATION_ROW(at);

    BRIDGE_SET(bag_t, items.head.count, slot[BAG], table, row, 3);
    BRIDGE_SET(bag_t, items.head.at, slot[BAG], table, row, 64);
    BRIDGE_LIST_SET(bag_t, items, slot[BAG], table, row, 2,
        probe == 23 ? 6u : 5u);
    BRIDGE_SET(bag_t, pairs.head.count, slot[BAG], table, row, 3);
    BRIDGE_SET(bag_t, pairs.head.at, slot[BAG], table, row, 64);
    BRIDGE_LIST_SET(bag_t, pairs, slot[BAG], table, row, 0,
        ((pair_t){ 6, probe == 24 ? 8 : 7 }));
    probe_in_place(table, row);
}

BRIDGE_FUNC(make)
{
    frame++;
    if (frame == 1)
        make_first();
    if (frame == 2)
        BRIDGE_RESIZE(bag_t, items, slot[BAG], id[0], probe == 22 ? 7 : 6);
    if (frame == 3)
        write_in_place();
    return (0);
}

static void look_row(uint32_t table, uint32_t row)
{
    char name[8];
    uint32_t count = BRIDGE_LIST_COUNT(bag_t, items, slot[BAG], table, row);
    uint32_t sum = 0;
    uint32_t len = BRIDGE_TEXT_COPY(bag_t, name, slot[BAG], table, row, name,
        probe == 3 ? 1 : sizeof(name));
    pair_t p = {};

    for (uint32_t i = 0; i < count; i++)
        sum += BRIDGE_LIST_GET(bag_t, items, slot[BAG], table, row, i);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "bag", count, sum);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "room", BRIDGE_LIST_ROOM(bag_t, items,
        slot[BAG], table, row), 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "name", len, len == 2 && probe != 3
        ? (uint32_t)(name[0] + name[1]) : 0);
    if (BRIDGE_LIST_COUNT(bag_t, pairs, slot[BAG], table, row))
        p = BRIDGE_LIST_GET(bag_t, pairs, slot[BAG], table, row, 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pair", BRIDGE_LIST_COUNT(bag_t, pairs,
        slot[BAG], table, row), (uint32_t)(p.x * 10 + p.y));
}

BRIDGE_FUNC(peek)
{
    uint64_t at;

    if (frame < 2 || (probe != 8 && probe != 9))
        return (0);
    at = BRIDGE_LOCATION(id[0]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "peek", BRIDGE_LIST_COUNT(bag_t, items,
        slot[BAG], BRIDGE_LOCATION_TABLE(at), BRIDGE_LOCATION_ROW(at)), 0);
    return (0);
}

BRIDGE_FUNC(look)
{
    uint32_t table;

    for (uint32_t s = 0; s < BRIDGE_SPANS(query); s++) {
        table = BRIDGE_SPAN_TABLE(query, s);
        for (uint32_t r = 0; r < BRIDGE_ROWS(table); r++)
            look_row(table, r);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "tag", BRIDGE_LIST_COUNT(tags_t, tags,
        slot[TAGS], (uint32_t)(id[0] >> 32), (uint32_t)id[0]),
        BRIDGE_LIST_GET(tags_t, tags, slot[TAGS], (uint32_t)(id[0] >> 32),
        (uint32_t)id[0], 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "hold", BRIDGE_LIST_COUNT(tags_t, tags,
        slot[HOLD], 0, 0), BRIDGE_LIST_GET(tags_t, tags, slot[HOLD], 0, 0, 0));
    return (0);
}

static void add_all(void)
{
    bridge_term_t make[4] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 }};
    bridge_term_t look[3] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    for (uint32_t k = 0; k < HOLD + 1u; k++)
        make[k].slot = slot[k];
    (void)BRIDGE_ADD_SYSTEM("make", "make", make, 4, slot, KINDS, nullptr,
        0);
    look[0].slot = slot[BAG];
    look[1].slot = slot[TAGS];
    look[2].slot = slot[HOLD];
    query = BRIDGE_ADD_SYSTEM("look", "look", look, 3, nullptr, 0, nullptr,
        0);
    look[0].slot = slot[PLAIN];
    look[1].slot = slot[BAG];
    (void)BRIDGE_ADD_SYSTEM("peek", "look", look, probe == 9 ? 2 : 1,
        nullptr, 0, nullptr, 0);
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
    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "game:pair_t", pair_t,
        BRIDGE_DELETE, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[BAG] = BRIDGE_COMPONENT("game:Bag", bag_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[TAGS] = BRIDGE_COMPONENT("game:Tags", tags_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    slot[PLAIN] = BRIDGE_COMPONENT("game:Plain", plain_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[HOLD] = BRIDGE_DECLARE(BRIDGE_STRUCT, "game:Hold", tags_t,
        BRIDGE_DELETE, BRIDGE_SINGLETON, BRIDGE_ON_DESTROY_REMOVE);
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

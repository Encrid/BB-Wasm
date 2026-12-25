/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t mark;
static uint32_t lit;
static uint32_t dim;
static uint32_t dark;
static uint32_t near;
static uint32_t ticks;
static uint32_t seen;
static uint32_t poking;
static uint32_t hearing;
static uint32_t kept;
static uint64_t first;
static uint64_t second;
static int64_t probe;

static void poke_cell(uint32_t table, bool bad)
{
    uint32_t rows = BRIDGE_ROWS(table);
    uint64_t stale = first + ((uint64_t)1 << 32);

    if (probe <= 2)
        (void)BRIDGE_GET(position_t, x, bad ? 99u : spot, table, 0);
    else if (probe <= 4)
        (void)BRIDGE_GET(position_t, x, spot, table, bad ? rows : rows - 1);
    else if (probe <= 6)
        (void)BRIDGE_ROWS(bad ? 1u << 20 : table);
    else if (probe <= 8)
        (void)BRIDGE_GET(position_t, x, spot, bad ? 0u : table, 0);
    else if (probe <= 10)
        (void)BRIDGE_GET_ID(marked_t, by, mark, bad ? stale : first);
    else if (probe <= 12)
        (void)BRIDGE_GET_ID(marked_t, by, mark, bad ? second : first);
    else if (probe <= 14)
        (void)BRIDGE_GET_ID(marked_t, by, near, bad ? second : first);
    else if (probe <= 16)
        BRIDGE_SET_ID(marked_t, by, near, bad ? stale : first, 7u);
}

static void poke_list(bool bad)
{
    uint32_t spans = BRIDGE_SPANS(poking);

    if (probe <= 18)
        (void)BRIDGE_SPAN_TABLE(poking, bad ? spans : spans - 1);
    else if (probe <= 20)
        (void)BRIDGE_SPANS(bad ? 99u : poking);
    else if (probe <= 22)
        (void)BRIDGE_TRIGGERS(bad ? 99u : hearing);
}

static void poke_sort(bool bad)
{
    bridge_sorted_t s = BRIDGE_SORT_BY(poking, nullptr);
    bridge_sorted_t forged = { probe <= 62 ? 0u : UINT32_MAX - 8u, 1 };

    if (probe <= 58)
        (void)BRIDGE_SORTED_ID(s, bad ? s.count : s.count - 1);
    else if (probe <= 60)
        s = BRIDGE_SORT(poking, marked_t, by, bad ? 99u : lit);
    else
        (void)BRIDGE_SORTED_ID(bad ? forged : s, 0);
}

static void poke_access(uint32_t table, bool bad)
{
    if (probe <= 66)
        (void)BRIDGE_GET(position_t, x, bad ? seen : spot, table, 0);
    else if (probe <= 68)
        BRIDGE_SET_ID(marked_t, by, bad ? mark : near, first, 7u);
    else if (probe <= 70)
        (void)BRIDGE_IS_ON(bad ? dim : lit, table, 0);
    else
        BRIDGE_SET_TOGGLE(bad ? dark : lit, table, 0, true);
}

static void poke_find(bool bad)
{
    uint32_t len = bad ? 1u << 30 : 9u;

#if defined(BRIDGE_MODULE_NATIVE)
    (void)bridge_native_find(BRIDGE_NATIVE_SELF, "game:Spot", len, 0);
#else
    (void)bridge_find_type("game:Spot", len, 0);
#endif
}

static void poke_late(uint32_t table, bool bad)
{
    if (probe >= 76)
        poke_find(bad);
    else if (probe >= 65 && probe <= 73)
        poke_access(table, bad);
    else if (probe < 65)
        poke_sort(bad);
}

static void poke_value(uint32_t table, bool bad)
{
    uint8_t small = 1;
    position_t p = { 3.0f, 0.0f };
    uint32_t word = 5;

    if (probe <= 26 && bad)
        BRIDGE_ATTACH(first, spot, small);
    else if (probe <= 26)
        BRIDGE_ATTACH(first, spot, p);
    else if (probe <= 28)
        (void)BRIDGE_IS_ON(bad ? spot : lit, table, 0);
    else if (probe <= 30)
        BRIDGE_COPY_FROM_SHARED(&word, bad ? 0u : kept, sizeof(word));
    else if (probe <= 32)
        BRIDGE_COPY_TO_SHARED(bad ? 0u : kept, &word, sizeof(word));
}

static void poke_ask(bool bad)
{
    uint64_t room[32];
    bridge_ask_t a = { "game:Spot", 9, 0, room, sizeof(room), 0 };

    if (bad && probe <= 36)
        a.room = 1u << 30;
    else if (bad)
        a.name_len = 1u << 30;
    (void)BRIDGE_COPY_DESCRIPTION(&a);
}

/*
** Fails with the code 999 or 0, which name no check. Only a native module
** fails with a code, so on BB-Wasm the probe does nothing.
*/
static void fail_unknown(bool bad)
{
#if defined(BRIDGE_MODULE_NATIVE)
    if (bad)
        BRIDGE_NATIVE_SELF->fail(BRIDGE_NATIVE_SELF, probe <= 52 ? 999u : 0u);
#else
    (void)bad;
#endif
}

static void poke_more(uint32_t table, bool bad)
{
    uint32_t rows = BRIDGE_ROWS(table);

    if (probe <= 34)
        (void)BRIDGE_ENTITY(table, bad ? rows : rows - 1);
    else if (probe <= 38)
        poke_ask(bad);
    else if (probe <= 40)
        (void)BRIDGE_GET(position_t, x, spot, bad ? 1u << 20 : table, 0);
    else if (probe <= 42)
        (void)BRIDGE_IS_ON(bad ? 99u : lit, table, 0);
    else if (probe <= 44)
        (void)BRIDGE_IS_ON(lit, table, bad ? rows : rows - 1);
    else if (probe <= 46)
        (void)BRIDGE_GET_ID(marked_t, by, ticks, 0);
    else if (probe <= 48)
        (void)BRIDGE_GET_ID(marked_t, by, mark, bad ? 0u : first);
    else if (probe <= 50)
        (void)BRIDGE_GET(position_t, y, bad ? lit : spot, table, 0);
    else if (probe <= 54)
        fail_unknown(bad);
    else if (probe <= 56)
        BRIDGE_SET(position_t, x, bad ? seen : spot, table, 0, 1.0f);
}

BRIDGE_FUNC(poke)
{
    uint32_t table = BRIDGE_SPAN_TABLE(poking, 0);
    bool bad = probe % 2 == 1;

    if (probe <= 16)
        poke_cell(table, bad);
    else if (probe <= 22)
        poke_list(bad);
    else if (probe >= 25 && probe <= 32)
        poke_value(table, bad);
    else if (probe >= 57)
        poke_late(table, bad);
    else if (probe >= 33)
        poke_more(table, bad);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "check passed", (uint32_t)probe, 0);
    return (0);
}

BRIDGE_FUNC(hear)
{
    uint32_t count = BRIDGE_TRIGGERS(hearing);

    if (probe != 23 && probe != 24)
        return (0);
    (void)BRIDGE_TRIGGER_ID(hearing, probe == 23 ? count : count - 1);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "check heard", (uint32_t)probe, count);
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[6] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    uint32_t changes[1];

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    lit = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    dim = BRIDGE_COMPONENT("game:Dim", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    dark = BRIDGE_COMPONENT("game:Dark", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    near = BRIDGE_COMPONENT("game:Near", marked_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED, BRIDGE_ON_DESTROY_REMOVE);
    ticks = BRIDGE_DECLARE(BRIDGE_STRUCT, "game:Ticks", marked_t,
        BRIDGE_DELETE, BRIDGE_SINGLETON, BRIDGE_ON_DESTROY_REMOVE);
    seen = BRIDGE_COMPONENT("seen:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = spot;
    terms[1].slot = lit;
    terms[2].slot = mark;
    terms[3].slot = near;
    terms[4].slot = dark;
    terms[5].slot = ticks;
    changes[0] = spot;
    poking = BRIDGE_ADD_SYSTEM("poke", "poke", terms, 6, changes, 1,
        nullptr, 0);
    hearing = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER, terms, 1, nullptr, 0,
        nullptr, 0);
}

static uint64_t make_spot(float x)
{
    position_t p = { x, 0.0f };
    marked_t on = { 0 };
    uint64_t id = BRIDGE_SPAWN();

    BRIDGE_ATTACH(id, spot, p);
    BRIDGE_ATTACH(id, lit, on);
    BRIDGE_ATTACH(id, dim, on);
    BRIDGE_ATTACH(id, dark, on);
    return (id);
}

static uint32_t reach_dim(void)
{
    uint64_t at = BRIDGE_LOCATION(first);
    uint32_t table = BRIDGE_LOCATION_TABLE(at);
    uint32_t row = BRIDGE_LOCATION_ROW(at);

    BRIDGE_SET_TOGGLE(dim, table, row, true);
    return (BRIDGE_IS_ON(dim, table, row) ? 1u : 0u);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    marked_t m = { 4 };

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    kept = BRIDGE_ALLOC(16);
    first = make_spot(1.0f);
    BRIDGE_ATTACH(first, mark, m);
    BRIDGE_ATTACH(first, near, m);
    second = make_spot(2.0f);
    if (probe == 75)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "init reached", reach_dim(), 0);
    if (probe == 46)
        BRIDGE_ATTACH(0, ticks, m);
    return (0);
}

BRIDGE_FUNC(reload)
{
    declare_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    if (probe == 74)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "shutdown reached", reach_dim(), 0);
    return (0);
}

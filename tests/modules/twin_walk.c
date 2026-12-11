/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define WALK_ROWS 8

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t lit;
static uint32_t shaping;
static uint32_t walking;
static int64_t mode;

static void walk_all(uint32_t table, const char *when)
{
    uint32_t seen = 0;
    uint32_t sum = 0;
    uint32_t row = BRIDGE_NEXT_ON(lit, table, 0);

    while (row < BRIDGE_ROWS(table)) {
        seen++;
        sum += row;
        row = BRIDGE_NEXT_ON(lit, table, row + 1);
    }
    if (*when == 'b')
        BRIDGE_LOG(BRIDGE_LOG_INFO, "walk before", seen, sum);
    else
        BRIDGE_LOG(BRIDGE_LOG_INFO, "walk after", seen, sum);
}

BRIDGE_FUNC(shape)
{
    uint32_t table = BRIDGE_SPAN_TABLE(shaping, 0);
    uint32_t row = 0;

    while (row < BRIDGE_ROWS(table)) {
        BRIDGE_SET_TOGGLE(lit, table, row,
            mode == 1 || (mode == 2 && (row == 2 || row == 5)));
        row++;
    }
    return (0);
}

BRIDGE_FUNC(walk)
{
    uint32_t table = BRIDGE_SPAN_TABLE(walking, 0);
    uint32_t row = mode == 2 ? 6 : 3;

    walk_all(table, "before");
    BRIDGE_SET_TOGGLE(lit, table, row, mode == 1);
    BRIDGE_SET_TOGGLE(lit, table, row, mode != 1);
    walk_all(table, "after");
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[2] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    lit = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = spot;
    terms[1].slot = lit;
    shaping = BRIDGE_ADD_SYSTEM("shape", "shape", terms, 2, nullptr, 0,
        nullptr, 0);
    walking = BRIDGE_ADD_SYSTEM("walk", "walk", terms, 2, nullptr, 0,
        nullptr, 0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    position_t p = { 0.0f, 0.0f };
    marked_t m = { 0 };
    uint64_t id;
    uint32_t i = 0;

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "mode");
    mode = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    while (i++ < WALK_ROWS) {
        id = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id, spot, p);
        BRIDGE_ATTACH(id, lit, m);
    }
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

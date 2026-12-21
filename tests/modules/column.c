/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "game.h"

    #define COLUMN_ROWS 8u
    #define COLUMN_FAR 0xFFFFFFFCu

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t lit;
static uint32_t mark;
static uint32_t shade;
static uint32_t seen;
static uint32_t copying;
static uint32_t looking;
static uint64_t lone;
static int64_t probe;

static void *own_end(uint32_t back)
{
    uintptr_t end = __builtin_wasm_memory_size(0) * 65536u;

    return ((void *)(end - back));
}

static void poke_span(uint32_t table, bool bad)
{
    float x[COLUMN_ROWS];
    uint32_t rows = BRIDGE_ROWS(table);

    if (probe <= 2)
        BRIDGE_COLUMN_GET(position_t, x, spot, table, 1, bad ? rows : rows - 1,
            x);
    else if (probe <= 4)
        BRIDGE_COLUMN_GET(position_t, x, bad ? 99u : spot, table, 0, 1, x);
    else if (probe <= 6)
        BRIDGE_COLUMN_GET(position_t, x, bad ? mark : spot, table, 0, 1, x);
    else if (probe <= 8)
        BRIDGE_COLUMN_GET(position_t, x, bad ? shade : spot, table, 0, 1, x);
    else if (probe == 9)
        BRIDGE_COLUMN_SET(marked_t, by, lit, table, 0, 1, (uint32_t[1]){});
    else if (probe == 10)
        BRIDGE_COLUMN_GET(marked_t, by, lit, table, 0, 1, (uint32_t[1]){});
}

static void poke_bounds(uint32_t table, bool bad)
{
    uint64_t room[2];
    uint64_t at = BRIDGE_LOCATION(lone);
    bridge_wasm_column_t c = { spot, table, 0, 1, 0, 4 };

    if (probe <= 12) {
        c.field = 4;
        c.width = bad ? 8 : 4;
    } else if (probe <= 14)
        c.field = bad ? COLUMN_FAR : 0;
    else if (probe <= 16)
        c.count = (uint32_t)acc_get_32(spot, BRIDGE_AT(table, 0),
            bad ? COLUMN_FAR : 0) * 0;
    else if (probe <= 18)
        c.table = bad ? 1u << 20 : table;
    else if (probe <= 20)
        c.table = bad ? BRIDGE_LOCATION_TABLE(at) : table;
    else if (probe <= 24) {
        c.first = probe <= 22 ? 0 : BRIDGE_ROWS(table);
        c.count = probe <= 22 ? 1u + bad : bad;
    }
    if (probe == 21 || probe == 22)
        acc_column_set(&c, own_end(4));
    else
        acc_column_get(&c, room);
}

static void sum_out(const float *x, uint32_t count)
{
    uint32_t sum = 0;
    uint32_t i = 0;

    while (i < count)
        sum += (uint32_t)x[i++];
    BRIDGE_LOG(BRIDGE_LOG_INFO, "column got", sum, count);
}

static void copy_rows(uint32_t table)
{
    float x[COLUMN_ROWS];
    position_t cells[COLUMN_ROWS];
    marked_t marks[COLUMN_ROWS];
    uint32_t rows = BRIDGE_ROWS(table);
    uint32_t i = 0;

    if (probe == 30 || probe == 32) {
        BRIDGE_COLUMN_GET(position_t, x, spot, table, probe == 32, rows
            - (probe == 32), x);
        sum_out(x, rows - (probe == 32));
    } else if (probe == 34) {
        BRIDGE_COLUMN_GET(position_t, x, spot, table, 0, rows, x);
        while (i < rows)
            x[i++] += 10.0f;
        BRIDGE_COLUMN_SET(position_t, x, spot, table, 0, rows, x);
    } else if (probe == 36) {
        BRIDGE_CELLS_GET(position_t, spot, table, 0, rows, cells);
        while (i < rows) {
            cells[i].x += 10.0f;
            cells[i++].y += 1.0f;
        }
        BRIDGE_CELLS_SET(position_t, spot, table, 0, rows, cells);
    } else if (probe == 38) {
        BRIDGE_CELLS_GET(marked_t, lit, table, 0, rows, marks);
        while (i < rows) {
            x[i] = (float)marks[i].by;
            i++;
        }
        sum_out(x, rows);
    }
}

BRIDGE_FUNC(copy)
{
    uint32_t table = BRIDGE_SPAN_TABLE(copying, 0);
    bool bad = probe % 2 == 1;

    if (probe >= 30) {
        copy_rows(table);
        return (0);
    }
    if (probe <= 10)
        poke_span(table, bad);
    else
        poke_bounds(table, bad);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "check passed", (uint32_t)probe, 0);
    return (0);
}

BRIDGE_FUNC(look)
{
    uint32_t table = BRIDGE_SPAN_TABLE(looking, 0);
    uint32_t rows = BRIDGE_ROWS(table);
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t r = 0;

    while (r < rows) {
        x += (uint32_t)BRIDGE_GET(position_t, x, spot, table, r);
        y += (uint32_t)BRIDGE_GET(position_t, y, spot, table, r);
        r++;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "look", x, y);
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[3] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    lit = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    shade = BRIDGE_COMPONENT("game:Shade", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    seen = BRIDGE_COMPONENT("seen:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = spot;
    terms[1].slot = lit;
    terms[2].slot = mark;
    copying = BRIDGE_ADD_SYSTEM("copy", "copy", terms, 3, nullptr, 0,
        nullptr, 0);
    terms[0].access = BRIDGE_READ;
    looking = BRIDGE_ADD_SYSTEM("look", "look", terms, 1, nullptr, 0,
        nullptr, 0);
}

static void spawn_all(void)
{
    position_t p;
    marked_t m;
    uint64_t id;
    uint32_t i = 0;

    while (i < COLUMN_ROWS) {
        p = (position_t){ (float)(i + 1), (float)(100 * (i + 1)) };
        m = (marked_t){ i };
        id = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id, spot, p);
        BRIDGE_ATTACH(id, lit, m);
        if (i == 0)
            BRIDGE_ATTACH(id, mark, m);
        i++;
    }
    p = (position_t){ 0.0f, 0.0f };
    lone = BRIDGE_SPAWN();
    BRIDGE_ATTACH(lone, shade, p);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    spawn_all();
    return (0);
}

BRIDGE_FUNC(reload)
{
    declare_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    uint64_t at = BRIDGE_LOCATION(lone);
    position_t p = { 0.0f, 0.0f };

    if (probe != 25 && probe != 26)
        return (0);
    BRIDGE_CELLS_SET(position_t, probe == 25 ? seen : shade,
        BRIDGE_LOCATION_TABLE(at), BRIDGE_LOCATION_ROW(at), 1, &p);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "shutdown wrote", 1, 0);
    return (0);
}

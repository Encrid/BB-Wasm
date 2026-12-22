/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"
#include "twin_gen.h"

BRIDGE_MODULE;

static uint32_t slot[5];
static uint32_t query;
static uint32_t dumping;
static uint32_t frame;
static uint32_t sum;
static uint64_t lone;
static int64_t seed;

static void call_cell(const twin_call_t *c, uint32_t t)
{
    uint32_t s = slot[c->slot];
    float f;
    uint32_t u;

    if (c->op == 0 && c->field < 2) {
        f = c->field ? BRIDGE_GET(position_t, y, s, t, c->first)
            : BRIDGE_GET(position_t, x, s, t, c->first);
        sum = twin_gen_mix(sum, &f, 4);
    } else if (c->op == 0) {
        u = BRIDGE_GET(marked_t, by, s, t, c->first);
        sum = twin_gen_mix(sum, &u, 4);
    } else if (c->field == 0)
        BRIDGE_SET(position_t, x, s, t, c->first,
            (float)twin_gen_value(frame, 0, 0));
    else if (c->field == 1)
        BRIDGE_SET(position_t, y, s, t, c->first,
            (float)twin_gen_value(frame, 0, 1));
    else
        BRIDGE_SET(marked_t, by, s, t, c->first, twin_gen_value(frame, 0, 2));
}

static void call_column(const twin_call_t *c, uint32_t t, float *x,
    uint32_t *by)
{
    uint32_t s = slot[c->slot];

    if (c->op == 2 && c->field == 0)
        BRIDGE_COLUMN_GET(position_t, x, s, t, c->first, c->count, x);
    else if (c->op == 2 && c->field == 1)
        BRIDGE_COLUMN_GET(position_t, y, s, t, c->first, c->count, x);
    else if (c->op == 2)
        BRIDGE_COLUMN_GET(marked_t, by, s, t, c->first, c->count, by);
    else if (c->field == 0)
        BRIDGE_COLUMN_SET(position_t, x, s, t, c->first, c->count, x);
    else if (c->field == 1)
        BRIDGE_COLUMN_SET(position_t, y, s, t, c->first, c->count, x);
    else
        BRIDGE_COLUMN_SET(marked_t, by, s, t, c->first, c->count, by);
    if (c->op == 2)
        sum = twin_gen_mix(sum, c->field < 2 ? (const void *)x : by,
            4 * c->count);
}

static void call_cells(const twin_call_t *c, uint32_t t, position_t *at,
    marked_t *marks)
{
    uint32_t s = slot[c->slot];

    if (c->op == 4 && c->field < 2)
        BRIDGE_CELLS_GET(position_t, s, t, c->first, c->count, at);
    else if (c->op == 4)
        BRIDGE_CELLS_GET(marked_t, s, t, c->first, c->count, marks);
    else if (c->field < 2)
        BRIDGE_CELLS_SET(position_t, s, t, c->first, c->count, at);
    else
        BRIDGE_CELLS_SET(marked_t, s, t, c->first, c->count, marks);
    if (c->op == 4)
        sum = twin_gen_mix(sum, c->field < 2 ? (const void *)at : marks,
            (c->field < 2 ? 8 : 4) * c->count);
}

/* Fills the buffers with the values that the frame writes. */
static void fill(float *x, uint32_t *by, position_t *at, marked_t *marks,
    uint32_t field)
{
    for (uint32_t k = 0; k < TWIN_GEN_ROWS; k++) {
        x[k] = (float)twin_gen_value(frame, k, field < 2 ? field : 0);
        by[k] = twin_gen_value(frame, k, 2);
        at[k] = (position_t){ (float)twin_gen_value(frame, k, 0),
            (float)twin_gen_value(frame, k, 1) };
        marks[k] = (marked_t){ twin_gen_value(frame, k, 2) };
    }
}

/*
** Makes one call of the seed in each frame, and logs the frame and the sum of
** the bytes that it read. A call that fails a check logs nothing.
*/
BRIDGE_FUNC(gen)
{
    float x[TWIN_GEN_ROWS];
    uint32_t by[TWIN_GEN_ROWS];
    position_t at[TWIN_GEN_ROWS];
    marked_t marks[TWIN_GEN_ROWS];
    twin_call_t c = twin_gen_call((uint64_t)seed, ++frame);
    uint32_t t = c.table == 0 ? BRIDGE_SPAN_TABLE(query, 0)
        : c.table == 1 ? BRIDGE_LOCATION_TABLE(BRIDGE_LOCATION(lone))
        : 1u << 20;

    fill(x, by, at, marks, c.field);
    sum = TWIN_GEN_BASIS;
    if (c.op < 2)
        call_cell(&c, t);
    else if (c.op < 4)
        call_column(&c, t, x, by);
    else
        call_cells(&c, t, at, marks);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "gen ok", frame, sum);
    return (0);
}

/* Logs the sum of each cell of the span, after the calls: x, y, then by. */
BRIDGE_FUNC(dump)
{
    position_t at[TWIN_GEN_ROWS];
    marked_t marks[TWIN_GEN_ROWS];
    uint32_t t = BRIDGE_SPAN_TABLE(dumping, 0);

    BRIDGE_CELLS_GET(position_t, slot[0], t, 0, TWIN_GEN_ROWS, at);
    BRIDGE_CELLS_GET(marked_t, slot[1], t, 0, TWIN_GEN_ROWS, marks);
    sum = twin_gen_mix(TWIN_GEN_BASIS, at, sizeof(at));
    sum = twin_gen_mix(sum, marks, sizeof(marks));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "gen dump", frame, sum);
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[3] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    slot[0] = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[1] = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[2] = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    slot[3] = BRIDGE_COMPONENT("game:Shade", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[4] = 1u << 20;
    for (uint32_t k = 0; k < 3; k++)
        terms[k].slot = slot[k];
    query = BRIDGE_ADD_SYSTEM("gen", "gen", terms, 3, nullptr, 0, nullptr,
        0);
    terms[0].access = BRIDGE_READ;
    dumping = BRIDGE_ADD_SYSTEM("dump", "dump", terms, 2, nullptr, 0,
        nullptr, 0);
}

static void spawn_all(void)
{
    position_t p = { 1.0f, 2.0f };
    marked_t m = { 7 };
    uint64_t id;

    for (uint32_t i = 0; i < TWIN_GEN_ROWS; i++) {
        p = (position_t){ (float)twin_gen_start((uint64_t)seed, i, 0),
            (float)twin_gen_start((uint64_t)seed, i, 1) };
        m = (marked_t){ twin_gen_start((uint64_t)seed, i, 2) };
        id = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id, slot[0], p);
        BRIDGE_ATTACH(id, slot[1], m);
        if (i == 0)
            BRIDGE_ATTACH(id, slot[2], m);
    }
    lone = BRIDGE_SPAWN();
    BRIDGE_ATTACH(lone, slot[3], p);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "seed");
    seed = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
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
    return (0);
}

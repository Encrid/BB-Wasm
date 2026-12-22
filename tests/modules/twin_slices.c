/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static uint32_t weight;
static uint32_t walker;
static uint32_t frame;
static uint32_t seed;
static int64_t count;

/*
** A system of BRIDGE_RUN_SPLIT: each call walks only the rows of its slice,
** and gives its bounds and the sum of its weights.
*/
BRIDGE_FUNC(walk)
{
    uint32_t first = 0;
    uint32_t end = 0;
    uint32_t sum = 0;
    uint32_t table;

    for (uint32_t s = 0; s < BRIDGE_SPANS(walker); s++) {
        table = BRIDGE_SPAN_TABLE(walker, s);
        first = BRIDGE_SLICE_FIRST(BRIDGE_ROWS(table));
        end = BRIDGE_SLICE_END(BRIDGE_ROWS(table));
        for (uint32_t row = first; row < end; row++)
            sum += BRIDGE_GET(marked_t, by, weight, table, row);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "slice rows", first, end);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "slice sum", first, sum);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "slice seed", first, seed);
    return (0);
}

BRIDGE_FUNC(act)
{
    marked_t v;

    frame++;
    if (frame == 1)
        for (uint32_t i = 0; i < (uint32_t)count; i++) {
            v.by = i + 1;
            BRIDGE_ATTACH(BRIDGE_SPAWN(), weight, v);
        }
    return (0);
}

BRIDGE_FUNC(init)
{
    bridge_term_t heavy[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "rows");
    count = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 10;
    frame = 0;
    seed = 7;
    weight = BRIDGE_COMPONENT("game:Weight", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    heavy[0].slot = weight;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, &weight, 1, nullptr, 0);
    walker = BRIDGE_ADD_SYSTEM_AS("walk", "walk", heavy, 1, nullptr, 0,
        nullptr, 0, BRIDGE_IDLE_RUN, BRIDGE_RUN_SPLIT);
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

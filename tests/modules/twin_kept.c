/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static const bridge_term_t LIT[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

static uint32_t lamp;
static uint32_t walker;
static uint32_t frame;
static int64_t probe;
static uint64_t ids[2];

/*
** Walks each table that the query of walk matches, with BRIDGE_NEXT_ON. A
** table that the walk emptied stays as a kept table: its rows are 0.
*/
BRIDGE_FUNC(walk)
{
    uint32_t rows = 0;
    uint32_t on = 0;
    uint32_t table;
    uint32_t row;

    for (uint32_t s = 0; s < BRIDGE_SPANS(walker); s++) {
        table = BRIDGE_SPAN_TABLE(walker, s);
        rows += BRIDGE_ROWS(table);
        row = BRIDGE_NEXT_ON(lamp, table, 0);
        while (row < BRIDGE_ROWS(table)) {
            on++;
            row = BRIDGE_NEXT_ON(lamp, table, row + 1);
        }
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "spans and rows", BRIDGE_SPANS(walker), rows);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows on", frame, on);
    return (0);
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    frame++;
    if (frame == 1)
        for (uint32_t i = 0; i < 2; i++) {
            ids[i] = BRIDGE_SPAWN();
            BRIDGE_ATTACH(ids[i], lamp, v);
        }
    if (frame == 2 && probe == 0)
        for (uint32_t i = 0; i < 2; i++)
            BRIDGE_DESTROY(ids[i]);
    return (0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    bridge_term_t lit[1] = { LIT[0] };

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
    lamp = BRIDGE_COMPONENT("game:Lamp", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    lit[0].slot = lamp;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, &lamp, 1, nullptr, 0);
    walker = BRIDGE_ADD_SYSTEM("walk", "walk", lit, 1, nullptr, 0, nullptr,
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

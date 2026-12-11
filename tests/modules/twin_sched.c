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
static uint32_t far;
static uint32_t seeing;
static uint64_t first;
static int64_t marks;

static int64_t get_int(const bridge_given_t *g, int64_t otherwise)
{
    if (!g || g->kind != BRIDGE_GIVEN_INT)
        return (otherwise);
    return (g->v.i);
}

static uint32_t count_rows(uint32_t query)
{
    uint32_t rows = 0;
    uint32_t s = 0;

    while (s < BRIDGE_SPANS(query)) {
        rows += BRIDGE_ROWS(BRIDGE_SPAN_TABLE(query, s));
        s++;
    }
    return (rows);
}

BRIDGE_FUNC(idler)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "idler ran", 0, 0);
    return (0);
}

BRIDGE_FUNC(marker)
{
    static const uint32_t rooms[4] = { 64, 64, 8, 1u << 30 };
    uint64_t room[8] = {};
    const bridge_change_t *c = (const bridge_change_t *)room;
    marked_t m = { 7 };
    uint32_t size;

    if (marks)
        BRIDGE_ATTACH(first, mark, m);
    size = BRIDGE_QUEUED(room, rooms[marks & 3]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "queued", size, c->kind);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "queued the slot",
        c->slot == mark && c->id == first ? 1u : 0u,
        ((const marked_t *)(c + 1))->by);
    return (0);
}

BRIDGE_FUNC(see)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "see rows", count_rows(seeing), 0);
    return (0);
}

static void add_all(enum bridge_idle idle, enum bridge_run run)
{
    bridge_term_t on_far[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    bridge_term_t on_mark[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    uint32_t marking;

    on_far[0].slot = far;
    on_mark[0].slot = mark;
    (void)BRIDGE_ADD_SYSTEM_AS("idler", "idle", on_far, 1, nullptr, 0,
        nullptr, 0, idle, BRIDGE_RUN_SHARED);
    marking = BRIDGE_ADD_SYSTEM("marker", "work", nullptr, 0, &mark, 1,
        nullptr, 0);
    seeing = BRIDGE_ADD_SYSTEM_AS("see", "work", on_mark, 1, nullptr, 0,
        &marking, 1, BRIDGE_IDLE_RUN, run);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    position_t p = { 0.0f, 0.0f };

    BRIDGE_COPY_GIVEN(&c);
    marks = get_int(BRIDGE_FIND_GIVEN(&c, "mark"), 1);
    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    far = BRIDGE_COMPONENT("game:Far", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    add_all((enum bridge_idle)get_int(BRIDGE_FIND_GIVEN(&c, "idle"), 1),
        (enum bridge_run)get_int(BRIDGE_FIND_GIVEN(&c, "run"), 1));
    first = BRIDGE_SPAWN();
    BRIDGE_ATTACH(first, spot, p);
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

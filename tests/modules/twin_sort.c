/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define RANK_FIELDS { int16_t rank; int8_t tier; double weight; }
    #define SORT_COUNT 6

BRIDGE_SCHEMA_STRUCT_TYPE(rank_t, RANK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(rank_t, RANK_FIELDS);

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t ranked;
static uint32_t mark;
static uint32_t flag;
static uint32_t ordering;
static uint64_t ids[SORT_COUNT];
static int64_t repeat;

static const float SORT_X[SORT_COUNT] = { 2.0f, -0.0f, 0.0f, -3.5f, 2.0f,
    1e30f };
static const int16_t SORT_RANK[SORT_COUNT] = { 3, -1, 3, -200, 0, -1 };
static const int8_t SORT_TIER[SORT_COUNT] = { 1, 0, -1, -128, 0, 127 };
static const double SORT_WEIGHT[SORT_COUNT] = { 0.5, -2.0, 0.5, 1e300,
    -0.0, 7.0 };
static const uint32_t SORT_MARK[SORT_COUNT] = { 5, UINT32_MAX, 1, 5, 0, 2 };

static uint32_t pack(bridge_sorted_t s)
{
    uint32_t packed = 0;
    uint32_t i = 0;
    uint32_t n;

    while (i < s.count) {
        n = 0;
        while (n < SORT_COUNT && ids[n] != BRIDGE_SORTED_ID(s, i))
            n++;
        packed = packed * 10u + n + 1u;
        i++;
    }
    return (packed);
}

static int32_t by_x_down(uint64_t a, uint64_t b)
{
    uint64_t at = BRIDGE_LOCATION(a);
    uint64_t bt = BRIDGE_LOCATION(b);
    float ax = BRIDGE_GET(position_t, x, spot, BRIDGE_LOCATION_TABLE(at),
        BRIDGE_LOCATION_ROW(at));
    float bx = BRIDGE_GET(position_t, x, spot, BRIDGE_LOCATION_TABLE(bt),
        BRIDGE_LOCATION_ROW(bt));

    return (ax > bx ? -1 : ax < bx);
}

BRIDGE_FUNC(order)
{
    bridge_sorted_t s = BRIDGE_SORT(ordering, position_t, x, spot);
    int64_t again = repeat;

    while (again-- > 0)
        s = BRIDGE_SORT(ordering, position_t, x, spot);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort x", pack(s), BRIDGE_SPANS(ordering));
    s = BRIDGE_SORT(ordering, rank_t, rank, ranked);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort rank", pack(s), s.count);
    s = BRIDGE_SORT(ordering, rank_t, tier, ranked);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort tier", pack(s), s.count);
    s = BRIDGE_SORT(ordering, rank_t, weight, ranked);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort weight", pack(s), s.count);
    s = BRIDGE_SORT(ordering, marked_t, by, mark);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort by", pack(s), s.count);
    s = BRIDGE_SORT_BY(ordering, by_x_down);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sort down", pack(s), s.count);
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[3] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    ranked = BRIDGE_COMPONENT("game:Rank", rank_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    flag = BRIDGE_DECLARE_TAG("game:Flag", BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = spot;
    terms[1].slot = ranked;
    terms[2].slot = mark;
    ordering = BRIDGE_ADD_SYSTEM("order", "order", terms, 3, nullptr, 0,
        nullptr, 0);
}

static void make_one(uint32_t i)
{
    position_t p = { SORT_X[i], 0.0f };
    rank_t r = { SORT_RANK[i], SORT_TIER[i], SORT_WEIGHT[i] };
    marked_t m = { SORT_MARK[i] };

    ids[i] = BRIDGE_SPAWN();
    BRIDGE_ATTACH(ids[i], spot, p);
    BRIDGE_ATTACH(ids[i], ranked, r);
    BRIDGE_ATTACH(ids[i], mark, m);
    if (i % 2 == 1)
        BRIDGE_ATTACH_ZEROED(ids[i], flag);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    uint32_t i = 0;

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "repeat");
    repeat = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    while (i < SORT_COUNT)
        make_one(i++);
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

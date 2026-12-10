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
static uint32_t ticks;
static uint32_t flag;
static uint32_t near;
static uint32_t looking;
static uint32_t hearing;
static uint64_t first;
static uint64_t second;
static char asked[32];
static uint32_t asked_len;
static int64_t keep;
static int64_t mark_by = 5;
static int64_t ticks_from = 1;

static void look_row(uint32_t table, uint32_t r)
{
    uint64_t id = BRIDGE_ENTITY(table, r);
    uint32_t has = BRIDGE_HAS(mark, id) ? 1u : 0u;
    uint32_t on = BRIDGE_IS_ON(lit, table, r) ? 1u : 0u;
    uint32_t alive = BRIDGE_IS_ALIVE(id) ? 100u : 0u;

    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach row", alive + has * 10u + on,
        has ? BRIDGE_GET(marked_t, by, mark, (uint32_t)id, 0) : 0u);
    if (!(keep & 4))
        BRIDGE_SET_TOGGLE(lit, table, r, !on);
}

static uint32_t has_kinds(uint64_t id)
{
    uint32_t has = BRIDGE_HAS(spot, id) ? 1u : 0u;

    has += BRIDGE_HAS(mark, id) ? 10u : 0u;
    has += BRIDGE_HAS(flag, id) ? 100u : 0u;
    has += BRIDGE_HAS(ticks, id) ? 1000u : 0u;
    has += BRIDGE_HAS(lit, id) ? 10000u : 0u;
    has += BRIDGE_HAS(near, id) ? 100000u : 0u;
    return (has);
}

BRIDGE_FUNC(look)
{
    uint32_t s = 0;
    uint32_t table;
    uint32_t r;

    while (s < BRIDGE_SPANS(looking)) {
        table = BRIDGE_SPAN_TABLE(looking, s);
        r = 0;
        while (r < BRIDGE_ROWS(table)) {
            look_row(table, r);
            r++;
        }
        s++;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach spans", BRIDGE_SPANS(looking), 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach has", has_kinds(first),
        has_kinds(second));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach stale",
        has_kinds(first + (keep & 32 ? 0 : (uint64_t)1 << 32)), 0);
    BRIDGE_SET(marked_t, by, ticks, 0, 0,
        BRIDGE_GET(marked_t, by, ticks, 0, 0) + 1u);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach ticks", BRIDGE_HAS(ticks, 0) ? 1u : 0u,
        BRIDGE_GET(marked_t, by, ticks, 0, 0));
    return (0);
}

BRIDGE_FUNC(change)
{
    position_t p = { 9.0f, 0.0f };
    marked_t on = { 0 };
    uint64_t id = BRIDGE_SPAWN();

    if (!(keep & 2))
        BRIDGE_DETACH(first, mark);
    if (!(keep & 1))
        BRIDGE_DESTROY(second);
    BRIDGE_ATTACH(id, spot, p);
    BRIDGE_ATTACH(id, lit, on);
    return (0);
}

BRIDGE_FUNC(gone)
{
    uint32_t dead = BRIDGE_LOCATION(second) == UINT64_MAX ? 1u : 0u;

    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach gone",
        BRIDGE_IS_ALIVE(second) ? 1u : 0u, dead);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach has gone", has_kinds(second), 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach first",
        BRIDGE_IS_ALIVE(first) ? 1u : 0u, BRIDGE_HAS(mark, first) ? 1u : 0u);
    return (0);
}

BRIDGE_FUNC(ask)
{
    uint64_t room[32];
    bridge_ask_t a = { asked, asked_len, 0, room, sizeof(room), 0 };
    const bridge_description_t *d = (const bridge_description_t *)room;
    const bridge_field_t *f;

    if (!asked_len || !BRIDGE_COPY_DESCRIPTION(&a) || d->field_count < 2) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "reach described", 0, 0);
        return (0);
    }
    f = BRIDGE_DESCRIBED_AT(&a, d->fields);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach described", d->declaration.size,
        d->field_count);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach field", f[1].offset,
        *(const uint8_t *)BRIDGE_DESCRIBED_AT(&a, f[1].name));
    return (0);
}

BRIDGE_FUNC(hear)
{
    uint32_t events = 0;
    uint32_t i = 0;

    while (i < BRIDGE_TRIGGERS(hearing)) {
        events |= BRIDGE_TRIGGER_EVENTS(hearing, i);
        i++;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reach heard", BRIDGE_TRIGGERS(hearing),
        events);
    return (0);
}

static void declare_types(void)
{
    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    lit = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    ticks = BRIDGE_DECLARE(BRIDGE_STRUCT, "game:Ticks", marked_t,
        BRIDGE_DELETE, BRIDGE_SINGLETON, BRIDGE_ON_DESTROY_REMOVE);
    flag = BRIDGE_DECLARE_TAG("game:Flag", BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    near = BRIDGE_COMPONENT("game:Near", marked_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED, BRIDGE_ON_DESTROY_REMOVE);
}

static void declare_all(void)
{
    bridge_term_t terms[4] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    uint32_t changes[3];

    declare_types();
    terms[0].slot = spot;
    terms[1].slot = lit;
    terms[2].slot = ticks;
    terms[3].slot = mark;
    changes[0] = spot;
    changes[1] = lit;
    changes[2] = mark;
    looking = BRIDGE_ADD_SYSTEM("look", "look", terms, 4, nullptr, 0,
        nullptr, 0);
    BRIDGE_ADD_SYSTEM("change", "change", terms, 1, changes, 3, nullptr, 0);
    BRIDGE_ADD_SYSTEM("gone", "gone", terms, 1, nullptr, 0, nullptr, 0);
    BRIDGE_ADD_SYSTEM("ask", "ask", terms, 1, nullptr, 0, nullptr, 0);
    hearing = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER | BRIDGE_ON_LEAVE,
        terms, 1, nullptr, 0, nullptr, 0);
}

static int64_t get_int(const bridge_given_t *g, int64_t otherwise)
{
    if (!g || g->kind != BRIDGE_GIVEN_INT)
        return (otherwise);
    return (g->v.i);
}

static void read_given(void)
{
    uint64_t room[32];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;
    const char *text;

    BRIDGE_COPY_GIVEN(&c);
    keep = get_int(BRIDGE_FIND_GIVEN(&c, "keep"), 0);
    mark_by = get_int(BRIDGE_FIND_GIVEN(&c, "mark"), mark_by);
    ticks_from = get_int(BRIDGE_FIND_GIVEN(&c, "ticks"), ticks_from);
    g = BRIDGE_FIND_GIVEN(&c, "ask");
    if (!g || g->kind != BRIDGE_GIVEN_TEXT || g->v.text.len > sizeof(asked))
        return;
    text = BRIDGE_GIVEN_AT(&c, g->v.text.at);
    while (asked_len < g->v.text.len) {
        asked[asked_len] = text[asked_len];
        asked_len++;
    }
}

static uint64_t make_spot(float x)
{
    position_t p = { x, 0.0f };
    marked_t on = { 0 };
    uint64_t id = BRIDGE_SPAWN();

    BRIDGE_ATTACH(id, spot, p);
    BRIDGE_ATTACH(id, lit, on);
    return (id);
}

BRIDGE_FUNC(init)
{
    marked_t m = {};
    marked_t t = {};

    declare_all();
    read_given();
    m.by = (uint32_t)mark_by;
    t.by = (uint32_t)ticks_from;
    first = make_spot(1.0f);
    if (!(keep & 16))
        BRIDGE_ATTACH(first, mark, m);
    BRIDGE_ATTACH(first, near, t);
    second = make_spot(2.0f);
    if (!(keep & 8))
        BRIDGE_ATTACH_ZEROED(second, flag);
    BRIDGE_ATTACH(0, ticks, t);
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

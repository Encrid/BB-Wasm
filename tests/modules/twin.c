/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static uint32_t position;
static uint32_t marked;
static uint32_t label;
static uint32_t moving;
static uint32_t hearing;
static int64_t step = 1;

BRIDGE_FUNC(move)
{
    uint32_t s = 0;
    uint32_t table;
    uint32_t r;

    while (s < BRIDGE_SPANS(moving)) {
        table = BRIDGE_SPAN_TABLE(moving, s);
        r = 0;
        while (r < BRIDGE_ROWS(table)) {
            BRIDGE_SET(position_t, x, position, table, r,
                BRIDGE_GET(position_t, x, position, table, r) + (float)step);
            r++;
        }
        BRIDGE_LOG(BRIDGE_LOG_INFO, "twin moved", s + 1,
            (uint32_t)BRIDGE_GET(position_t, x, position, table, 0));
        s++;
    }
    return (0);
}

static uint32_t add_bytes(const char *text, uint32_t len)
{
    uint32_t sum = 0;
    uint32_t i = 0;

    while (i < len) {
        sum += (uint8_t)text[i];
        i++;
    }
    return (sum);
}

BRIDGE_FUNC(hear)
{
    char text[32];
    uint64_t at = BRIDGE_LOCATION(BRIDGE_TRIGGER_ID(hearing, 0));
    uint32_t table = BRIDGE_LOCATION_TABLE(at);
    uint32_t row = BRIDGE_LOCATION_ROW(at);
    uint32_t len = BRIDGE_GET(label_t, text.len, label, table, row);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "twin heard", BRIDGE_TRIGGERS(hearing),
        BRIDGE_GET(marked_t, by, marked, table, row));
    if (len > sizeof(text))
        len = sizeof(text);
    BRIDGE_COPY_FROM_SHARED(text,
        BRIDGE_GET(label_t, text.at, label, table, row), len);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "twin label", len, add_bytes(text, len));
    return (0);
}

static int64_t get_int(const bridge_given_t *g, int64_t otherwise)
{
    if (!g || g->kind != BRIDGE_GIVEN_INT)
        return (otherwise);
    return (g->v.i);
}

static void declare_all(bridge_given_copy_t *c)
{
    bridge_term_t moved[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};
    bridge_term_t heard[2] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    position = BRIDGE_COMPONENT("game:Position", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    marked = BRIDGE_COMPONENT("game:Marked", marked_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    label = BRIDGE_COMPONENT("game:Label", label_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    moved[0].slot = position;
    heard[0].slot = marked;
    heard[1].slot = label;
    moving = BRIDGE_ADD_SYSTEM("move", "update", moved, 1, nullptr, 0,
        nullptr, 0);
    hearing = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER, heard, 2, nullptr, 0,
        nullptr, 0);
    BRIDGE_COPY_GIVEN(c);
    step = get_int(BRIDGE_FIND_GIVEN(c, "step"), 1);
}

static void attach_label(uint64_t id, const bridge_given_copy_t *c)
{
    const bridge_given_t *g = BRIDGE_FIND_GIVEN(c, "label");
    label_t l = {};

    if (!g || g->kind != BRIDGE_GIVEN_TEXT)
        return;
    l.text.len = g->v.text.len;
    l.text.at = BRIDGE_ALLOC(l.text.len);
    BRIDGE_COPY_TO_SHARED(l.text.at, BRIDGE_GIVEN_AT(c, g->v.text.at),
        l.text.len);
    BRIDGE_ATTACH(id, label, l);
}

BRIDGE_FUNC(init)
{
    uint64_t room[32];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    position_t p = {};
    marked_t m = {};
    uint64_t id;

    declare_all(&c);
    m.by = (uint32_t)get_int(BRIDGE_FIND_GIVEN(&c, "mark"), 7);
    id = BRIDGE_SPAWN();
    BRIDGE_ATTACH(id, position, p);
    BRIDGE_ATTACH(id, marked, m);
    attach_label(id, &c);
    return (0);
}

BRIDGE_FUNC(reload)
{
    uint64_t room[32];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };

    declare_all(&c);
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

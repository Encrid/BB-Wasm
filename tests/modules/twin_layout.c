/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

/*
** The layouts of st:X that a reload meets. V is the layout: 0 spawns three
** entities of X, and each other one changes one thing of layout 0, as the
** layouts of tests/modules/nlayout in BB-Native do.
*/
#if V == 9
    #define SWITCH_VALUES { OFF, AUTO, ON }
#elif V == 10
    #define SWITCH_VALUES { OFF, ON, AUTO, MAX }
#elif V == 12
    #define SWITCH_VALUES { OFF, ON }
#else
    #define SWITCH_VALUES { OFF, ON, AUTO }
#endif

#if V == 14
BRIDGE_SCHEMA_ENUM_TYPE(switch_t, int16_t, SWITCH_VALUES);
BRIDGE_SCHEMA_ENUM_DESC(switch_t, int16_t, SWITCH_VALUES);
#else
BRIDGE_SCHEMA_ENUM_TYPE(switch_t, int8_t, SWITCH_VALUES);
BRIDGE_SCHEMA_ENUM_DESC(switch_t, int8_t, SWITCH_VALUES);
#endif

#if V == 8
    #define VEC_FIELDS { uint16_t y; uint16_t x; uint16_t z; }
#elif V == 11
    #define VEC_FIELDS { uint16_t x; }
#else
    #define VEC_FIELDS { uint16_t x; uint16_t y; }
#endif

BRIDGE_SCHEMA_STRUCT_TYPE(vec_t, VEC_FIELDS);
#if V != 13
BRIDGE_SCHEMA_STRUCT_DESC(vec_t, VEC_FIELDS);
#endif

#if V == 1
    #define X_FIELDS { uint32_t a; uint16_t b; uint8_t arr[4]; \
        vec_t at; switch_t mode; uint32_t added; }
#elif V == 2
    #define X_FIELDS { switch_t mode; vec_t at; uint8_t arr[4]; \
        uint16_t b; uint32_t a; }
#elif V == 3
    #define X_FIELDS { uint32_t a; uint16_t b; uint8_t arr[6]; \
        vec_t at; switch_t mode; }
#elif V == 4
    #define X_FIELDS { uint32_t a; uint8_t arr[4]; vec_t at; \
        switch_t mode; }
#elif V == 5
    #define X_FIELDS { uint32_t a; uint16_t b; uint8_t arr[2]; \
        vec_t at; switch_t mode; }
#elif V == 6 || V == 15
    #define X_FIELDS { uint32_t a; uint16_t bee; uint8_t arr[4]; \
        vec_t at; switch_t mode; }
#elif V == 7
    #define X_FIELDS { uint32_t a; uint32_t b; uint8_t arr[4]; \
        vec_t at; switch_t mode; }
#elif V == 13
    #define X_FIELDS { uint32_t a; uint16_t b; uint8_t arr[4]; \
        switch_t mode; vec_t at; }
#else
    #define X_FIELDS { uint32_t a; uint16_t b; uint8_t arr[4]; \
        vec_t at; switch_t mode; }
#endif

BRIDGE_SCHEMA_STRUCT_TYPE(x_t, X_FIELDS);
#if V == 15
BRIDGE_SCHEMA_STRUCT_DESC_WAS(x_t, { bee b; }, X_FIELDS);
#else
BRIDGE_SCHEMA_STRUCT_DESC(x_t, X_FIELDS);
#endif
#if defined(OTHER)
BRIDGE_SCHEMA_STRUCT_TYPE(y_t, { vec_t at; });
BRIDGE_SCHEMA_STRUCT_DESC(y_t, { vec_t at; });
#endif

BRIDGE_MODULE;

typedef struct sums {
    uint32_t n;
    uint32_t a;
    uint32_t b;
    uint32_t arr;
    uint32_t at_x;
    uint32_t at_y;
    uint32_t mode;
    uint32_t more;
} sums_t;

static uint32_t x_slot;
static uint32_t reading;

#if V == 0

BRIDGE_FUNC(spawn)
{
    x_t value = {};
    uint64_t id;

    for (uint32_t i = 0; i < 3; i++) {
        value.a = 1000 + i;
        value.b = (uint16_t)(20 + i);
        value.at.x = (uint16_t)(5 + i);
        value.at.y = (uint16_t)(6 + i);
        value.mode = ON;
        for (uint32_t k = 0; k < 4; k++)
            value.arr[k] = (uint8_t)(1 + k + i);
        id = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id, x_slot, value);
    }
    return (0);
}

#else

BRIDGE_FUNC(spawn)
{
    return (0);
}

#endif

static void add_arr(sums_t *s, uint32_t t, uint32_t r)
{
    s->arr += BRIDGE_GET(x_t, arr[0], x_slot, t, r);
    s->arr += BRIDGE_GET(x_t, arr[1], x_slot, t, r);
#if V != 5
    s->arr += BRIDGE_GET(x_t, arr[2], x_slot, t, r);
    s->arr += BRIDGE_GET(x_t, arr[3], x_slot, t, r);
#endif
#if V == 3
    s->arr += BRIDGE_GET(x_t, arr[4], x_slot, t, r);
    s->arr += BRIDGE_GET(x_t, arr[5], x_slot, t, r);
#endif
}

static void add_row(sums_t *s, uint32_t t, uint32_t r)
{
    s->n++;
    s->a += BRIDGE_GET(x_t, a, x_slot, t, r);
#if V == 6 || V == 15
    s->b += BRIDGE_GET(x_t, bee, x_slot, t, r);
#elif V != 4
    s->b += BRIDGE_GET(x_t, b, x_slot, t, r);
#endif
    add_arr(s, t, r);
    s->at_x += BRIDGE_GET(x_t, at.x, x_slot, t, r);
#if V != 11
    s->at_y += BRIDGE_GET(x_t, at.y, x_slot, t, r);
#endif
#if V == 8
    s->more += BRIDGE_GET(x_t, at.z, x_slot, t, r);
#elif V == 1
    s->more += BRIDGE_GET(x_t, added, x_slot, t, r);
#endif
    s->mode += (uint32_t)BRIDGE_GET(x_t, mode, x_slot, t, r);
}

BRIDGE_FUNC(look)
{
    sums_t s = {};
    uint32_t t;

    for (uint32_t i = 0; i < BRIDGE_SPANS(reading); i++) {
        t = BRIDGE_SPAN_TABLE(reading, i);
        for (uint32_t r = 0; r < BRIDGE_ROWS(t); r++)
            add_row(&s, t, r);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "values, and the sum of a", s.n, s.a);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "the sums of b, and of arr", s.b, s.arr);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "the sums of at.x, and of at.y", s.at_x,
        s.at_y);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "the sums of mode, and of what was added",
        s.mode, s.more);
    return (0);
}

BRIDGE_FUNC(init)
{
    bridge_term_t one[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

#if defined(OTHER)
    (void)BRIDGE_COMPONENT("st:Y", y_t, BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    (void)one;
    return (0);
#endif
    (void)BRIDGE_DECLARE(BRIDGE_ENUM, "st:switch_t", switch_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
#if V == 13
    (void)BRIDGE_DECLARE_TAG("st:vec_t", BRIDGE_STRIP, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
#else
    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "st:vec_t", vec_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
#endif
    x_slot = BRIDGE_COMPONENT("st:X", x_t, BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    (void)BRIDGE_ADD_SYSTEM("spawn", "spawn", nullptr, 0, &x_slot, 1,
        nullptr, 0);
    one[0].slot = x_slot;
    reading = BRIDGE_ADD_SYSTEM("look", "look", one, 1, nullptr, 0, nullptr,
        0);
    return (0);
}

BRIDGE_FUNC(reload)
{
    return (init());
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

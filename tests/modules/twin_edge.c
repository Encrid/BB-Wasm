/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

#ifndef EDGE
    #define EDGE 0
#endif

    #define KINDS_OF(first) { first b; char c; int8_t i8; uint8_t u8; \
        int16_t i16; uint16_t u16; int32_t i32; uint32_t u32; int64_t i64; \
        uint64_t u64; float f; bridge_ref_keep_t keep; \
        bridge_ref_clear_t clear; bridge_ref_cascade_t cascade; \
        BRIDGE_LIST(uint32_t, 2) list; }
    #define KINDS_FIELDS KINDS_OF(bool)
    #define BYTES_FIELDS KINDS_OF(uint8_t)

BRIDGE_SCHEMA_STRUCT_TYPE(kinds_t, KINDS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(kinds_t, KINDS_FIELDS);
    #define POCKET_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(bytes_t, BYTES_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(bytes_t, BYTES_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(pocket_t, POCKET_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pocket_t, POCKET_FIELDS);

#if EDGE == 0
    #define NAMED_FIELDS { uint32_t b; }
    #define NAMED_FIELD b
BRIDGE_SCHEMA_STRUCT_TYPE(named_t, NAMED_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(named_t, NAMED_FIELDS);
#elif EDGE == 1
    #define NAMED_FIELDS { uint32_t bee; }
    #define NAMED_FIELD bee
BRIDGE_SCHEMA_STRUCT_TYPE(named_t, NAMED_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC_WAS(named_t, { bee b; }, NAMED_FIELDS);
#else
    #define NAMED_FIELDS { uint32_t bee; }
    #define NAMED_FIELD bee
BRIDGE_SCHEMA_STRUCT_TYPE(named_t, NAMED_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(named_t, NAMED_FIELDS);
#endif

#if defined(BRIDGE_MODULE_NATIVE)
    #define EDGE_PUT(from, len) bridge_native_put(BRIDGE_NATIVE_SELF, from, len)
    #define EDGE_STATE(T, ...) \
        BRIDGE_NATIVE_STATE(BRIDGE_NATIVE_SELF, T, __VA_ARGS__)
    #define EDGE_CALL(entry, at) BRIDGE_NATIVE_SELF->entry(BRIDGE_NATIVE_SELF, at)
#else
    #define EDGE_PUT(from, len) bridge_put(from, len)
    #define EDGE_STATE(T, ...) BRIDGE_STATE(T, __VA_ARGS__)
    #define EDGE_CALL(entry, at) bridge_##entry(at)
#endif

BRIDGE_MODULE;

enum { STAMP, HOLD, KINDS, NAMED, POCKET, SLOTS };

enum {
    END = 1, OBSERVER_END = 2, AGAIN = 3, OBSERVER_AGAIN = 4, INIT_END = 5,
    SHUTDOWN_AGAIN = 6, RELOAD_END = 7,
    UNLOAD_STRIP = 10, UNLOAD_SWEEP = 11, UNLOAD_DELETE = 12, HOLDER = 19,
    SIZE_DECLARE = 20, SIZE_OBSERVE = 21, SIZE_DESCRIBE = 22,
    SIZE_CLONE = 23, SIZE_RESIZE = 24, SIZE_HOLDERS = 25, SIZE_RIGHT = 29,
    HUSK = 30, NO_HUSK = 31,
    QUEUE_DETACH = 40, QUEUE_ATTACH = 41, QUEUE_CLONE = 42,
    KIND_EACH = 50, KIND_BYTE = 51, KIND_NO_COPY = 52,
    WALK_NOT = 60, WALK_AND = 61, BEFORE = 65, NO_BEFORE = 66,
    LOG_NOTICE = 70, LOG_INFO = 71, LOG_ERR = 72,
    LIST_BACK = 80, LIST_BELOW = 81, LIST_HEAP = 82, POCKET_ONE = 85,
    POCKET_NONE = 86,
    RENAMED = 90
};

static uint32_t slot[SLOTS];
static uint32_t frame;
static int64_t probe;
static uint64_t id[3];
static uint32_t walking;
static uint32_t naming;
static uint32_t looking;

static uint32_t sized(uint32_t bytes, int64_t wrong)
{
    return (probe == wrong ? bytes - 4u : bytes);
}

static void make(void)
{
    marked_t m = { 1 };
    kinds_t k = {};
    named_t n = { 7 };
    pocket_t o = { { { 0, probe == POCKET_ONE }, { 5 } } };

    k.list.head.count = 2;
    k.list.items[0] = 7;
    k.list.items[1] = 9;
    for (uint32_t i = 0; i < 3; i++) {
        id[i] = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id[i], slot[STAMP], m);
    }
    BRIDGE_ATTACH(id[0], slot[HOLD], m);
    BRIDGE_ATTACH(id[1], slot[KINDS], k);
    if (probe == RENAMED)
        BRIDGE_ATTACH(id[1], slot[NAMED], n);
    if (probe == POCKET_ONE || probe == POCKET_NONE)
        BRIDGE_ATTACH(id[1], slot[POCKET], o);
    if (probe == LOG_NOTICE)
        BRIDGE_LOG(BRIDGE_LOG_NOTICE, "a line of a level", frame, 0);
    if (probe == LOG_INFO)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "a line of a level", frame, 0);
    if (probe == LOG_ERR)
        BRIDGE_LOG(BRIDGE_LOG_ERR, "a line of a level", frame, 0);
}

static void call_sized(void)
{
    uint64_t room[1] = {};

    BRIDGE_LOG(BRIDGE_LOG_INFO, "described", frame, EDGE_CALL(describe,
        EDGE_STATE(bridge_lookup_t, sized(sizeof(bridge_lookup_t),
        SIZE_DESCRIBE), EDGE_PUT("game:Stamp", 10), 10, 0, EDGE_PUT(room, 8),
        0)));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", frame, EDGE_CALL(clone,
        EDGE_STATE(bridge_clone_t, sized(sizeof(bridge_clone_t),
        SIZE_CLONE), 1, EDGE_PUT(&id[2], 8), EDGE_PUT(room, 8))));
    EDGE_CALL(resize, EDGE_STATE(bridge_resize_t,
        sized(sizeof(bridge_resize_t), SIZE_RESIZE), slot[KINDS], id[1],
        (uint32_t)offsetof(kinds_t, list), 2));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "resized", frame, 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders", frame, EDGE_CALL(holders,
        EDGE_STATE(bridge_holders_t, sized(sizeof(bridge_holders_t),
        SIZE_HOLDERS), slot[KINDS], id[0], EDGE_PUT(room, 8), 8)));
}

static void queue(void)
{
    uint64_t room[8] = {};
    const bridge_change_t *c = (const bridge_change_t *)room;
    marked_t m = { 2 };
    uint64_t copy = 0;

    if (probe == QUEUE_DETACH)
        BRIDGE_DETACH(id[1], slot[STAMP]);
    if (probe == QUEUE_ATTACH)
        BRIDGE_ATTACH(id[1], slot[STAMP], m);
    if (probe == QUEUE_CLONE)
        (void)BRIDGE_CLONE(&id[2], &copy, 1);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "queued", BRIDGE_QUEUED(room, sizeof(room)),
        c->kind);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "queued the value", c->size,
        c->slot == slot[STAMP] && c->id == id[1] ? 1u : 0u);
}

static uint32_t on_clone_of(const char *name, uint32_t name_len)
{
    uint64_t room[160] = {};
    bridge_ask_t a = { name, name_len, 0, room, sizeof(room), 0 };
    uint32_t size = BRIDGE_COPY_DESCRIPTION(&a);

    if (!size || size > sizeof(room))
        return (0);
    return (((const bridge_description_t *)room)->on_clone);
}

static void describe_kinds(void)
{
    uint64_t room[160] = {};
    bridge_ask_t a = { "game:Kinds", 10, 0, room, sizeof(room), 0 };
    const bridge_description_t *d = (const bridge_description_t *)room;
    const bridge_field_t *f;
    uint32_t size;

    BRIDGE_LOG(BRIDGE_LOG_INFO, "on_clone of stamp and kinds",
        on_clone_of("game:Stamp", 10), on_clone_of("game:Kinds", 10));
    size = BRIDGE_COPY_DESCRIPTION(&a);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "kinds described", size, d->field_count);
    if (!size || size > sizeof(room))
        return;
    f = BRIDGE_DESCRIBED_AT(&a, d->fields);
    for (uint32_t i = 0; i < d->field_count; i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "field", i, f[i].kind);
}

static void resize_list(void)
{
    if (frame == 2)
        BRIDGE_RESIZE(kinds_t, list, slot[KINDS], id[1], 4);
    if (frame == 3 && probe == LIST_BACK)
        BRIDGE_RESIZE(kinds_t, list, slot[KINDS], id[1], 2);
    if (frame == 3 && probe == LIST_BELOW)
        BRIDGE_RESIZE(kinds_t, list, slot[KINDS], id[1], 1);
}

static void husk(void)
{
    if (frame == 2)
        BRIDGE_DESTROY(id[0]);
    if (frame == 3) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "husk alive and holds", BRIDGE_IS_ALIVE(
            id[0]) ? 1u : 0u, BRIDGE_HAS(slot[HOLD], id[0]) ? 1u : 0u);
        BRIDGE_LOG(BRIDGE_LOG_INFO, "husk stamp", frame,
            BRIDGE_HAS(slot[STAMP], id[0]) ? 1u : 0u);
        if (BRIDGE_HAS(slot[HOLD], id[0]))
            BRIDGE_DETACH(id[0], slot[HOLD]);
    }
    if (frame == 4)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "husk after the detach", frame,
            BRIDGE_IS_ALIVE(id[0]) ? 1u : 0u);
}

static void act_on(int64_t group)
{
    if (group == 2 && frame == 2)
        call_sized();
    if (group == 3)
        husk();
    if (group == 4 && frame == 2)
        queue();
    if (group == 5 && frame == 2)
        describe_kinds();
    if (group == 8 && probe <= LIST_HEAP)
        resize_list();
}

BRIDGE_FUNC(act)
{
    frame++;
    if (frame == 1)
        make();
    if (frame == 2 && probe == END)
        return (BRIDGE_END);
    if (frame == 2 && probe == AGAIN)
        return (BRIDGE_AGAIN);
    act_on(probe / 10);
    return (0);
}

BRIDGE_FUNC(hear)
{
    if (probe == OBSERVER_END)
        return (BRIDGE_END);
    if (probe == OBSERVER_AGAIN)
        return (BRIDGE_AGAIN);
    return (0);
}

BRIDGE_FUNC(raw)
{
    return (0);
}

BRIDGE_FUNC(first)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", frame, 1);
    return (0);
}

BRIDGE_FUNC(second)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", frame, 2);
    return (0);
}

static uint32_t count_rows(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < BRIDGE_SPANS(q); s++)
        rows += BRIDGE_ROWS(BRIDGE_SPAN_TABLE(q, s));
    return (rows);
}

static void look_row(uint32_t table, uint32_t row)
{
    uint32_t count = BRIDGE_LIST_COUNT(kinds_t, list, slot[KINDS], table,
        row);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "list", count, count
        ? BRIDGE_LIST_GET(kinds_t, list, slot[KINDS], table, row, 0) : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "room", frame,
        BRIDGE_LIST_ROOM(kinds_t, list, slot[KINDS], table, row));
    if (probe != POCKET_ONE && probe != POCKET_NONE)
        return;
    count = BRIDGE_LIST_COUNT(pocket_t, items, slot[POCKET],
        (uint32_t)(id[1] >> 32), (uint32_t)id[1]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pocket", count, count
        ? BRIDGE_LIST_GET(pocket_t, items, slot[POCKET],
        (uint32_t)(id[1] >> 32), (uint32_t)id[1], 0) : 0);
}

BRIDGE_FUNC(look)
{
    uint32_t table;

    if (probe / 10 != 8)
        return (0);
    for (uint32_t s = 0; s < BRIDGE_SPANS(looking); s++) {
        table = BRIDGE_SPAN_TABLE(looking, s);
        for (uint32_t r = 0; r < BRIDGE_ROWS(table); r++)
            look_row(table, r);
    }
    return (0);
}

BRIDGE_FUNC(walk)
{
    if (probe == WALK_NOT || probe == WALK_AND)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "walk", frame, count_rows(walking));
    return (0);
}

BRIDGE_FUNC(name)
{
    uint32_t table;

    if (probe != RENAMED)
        return (0);
    for (uint32_t s = 0; s < BRIDGE_SPANS(naming); s++) {
        table = BRIDGE_SPAN_TABLE(naming, s);
        for (uint32_t r = 0; r < BRIDGE_ROWS(table); r++)
            BRIDGE_LOG(BRIDGE_LOG_INFO, "named", frame,
                BRIDGE_GET(named_t, NAMED_FIELD, slot[NAMED], table, r));
    }
    return (0);
}

static void declare_raw(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    t[0].slot = slot[STAMP];
    BRIDGE_LOG(BRIDGE_LOG_INFO, "raw", EDGE_CALL(declare,
        EDGE_STATE(bridge_declaration_t,
        sized(sizeof(bridge_declaration_t), SIZE_DECLARE),
        EDGE_PUT("game:Raw", 8), 8, BRIDGE_TAG, 0, 1, 0, 0, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE, BRIDGE_ON_CLONE_COPY)),
        EDGE_CALL(observe, EDGE_STATE(bridge_observer_statement_t,
        sized(sizeof(bridge_observer_statement_t), SIZE_OBSERVE),
        EDGE_PUT("raw", 3), 3, BRIDGE_ON_ENTER,
        EDGE_PUT(t, sizeof(t)), 1, 0, 0, 0, 0)));
}

static enum bridge_on_unload policy(void)
{
    if (probe == UNLOAD_STRIP)
        return (BRIDGE_STRIP);
    if (probe == UNLOAD_SWEEP)
        return (BRIDGE_SWEEP);
    return (BRIDGE_DELETE);
}

static void declare_all(void)
{
    slot[STAMP] = probe == KIND_NO_COPY
        ? BRIDGE_COMPONENT_NO_COPY("game:Stamp", marked_t, policy(),
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_COMPONENT("game:Stamp", marked_t, policy(),
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[KINDS] = probe == KIND_BYTE
        ? BRIDGE_COMPONENT("game:Kinds", bytes_t, policy(),
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_COMPONENT("game:Kinds", kinds_t, policy(),
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[NAMED] = BRIDGE_COMPONENT("game:Named", named_t, policy(),
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[POCKET] = BRIDGE_COMPONENT("game:Pocket", pocket_t, policy(),
        BRIDGE_DIRECT_INDEXED, BRIDGE_ON_DESTROY_REMOVE);
}

static void add_ordered(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};
    uint32_t first;

    t[0].slot = slot[HOLD];
    first = BRIDGE_OBSERVER("first", BRIDGE_ON_ENTER, t, 1, nullptr, 0,
        nullptr, 0);
    (void)BRIDGE_OBSERVER("second", BRIDGE_ON_ENTER, t, 1, nullptr, 0,
        &first, probe == BEFORE ? 1 : 0);
}

static void declare_hold(void)
{
    slot[HOLD] = BRIDGE_COMPONENT("game:Hold", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, probe == NO_HUSK || probe / 10 == 1
        ? BRIDGE_ON_DESTROY_REMOVE : BRIDGE_ON_DESTROY_KEEP);
}

static void add_all(void)
{
    bridge_term_t t[2] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_NOT, 0 }};

    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, slot, SLOTS, nullptr,
        0);
    t[0].slot = slot[STAMP];
    t[1].slot = slot[HOLD];
    if (probe == WALK_AND)
        t[1].oper = BRIDGE_AND;
    walking = BRIDGE_ADD_SYSTEM("walk", "act", t, 2, nullptr, 0, nullptr, 0);
    (void)BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER, t, 1, nullptr, 0, nullptr,
        0);
    t[0].slot = slot[NAMED];
    naming = BRIDGE_ADD_SYSTEM("name", "act", t, 1, nullptr, 0, nullptr, 0);
    t[0].slot = slot[KINDS];
    t[1] = (bridge_term_t){ slot[POCKET], BRIDGE_READ, BRIDGE_OPTIONAL, 0 };
    looking = BRIDGE_ADD_SYSTEM("look", "act", t, 2, nullptr, 0, nullptr, 0);
    if (probe == BEFORE || probe == NO_BEFORE)
        add_ordered();
}

static void set_up(void)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    declare_hold();
    if (probe == HOLDER)
        return;
    declare_all();
    add_all();
    if (probe / 10 == 2)
        declare_raw();
}

BRIDGE_FUNC(init)
{
    frame = 0;
    set_up();
    return (probe == INIT_END ? BRIDGE_END : 0);
}

BRIDGE_FUNC(reload)
{
    frame = 10;
    set_up();
    return (probe == RELOAD_END ? BRIDGE_END : 0);
}

BRIDGE_FUNC(shutdown)
{
    return (probe == SHUTDOWN_AGAIN ? BRIDGE_AGAIN : 0);
}

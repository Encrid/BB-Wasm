/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

enum { A, B, S, T, KINDS };

static uint32_t slot[KINDS];
static uint32_t query[3];
static uint32_t frame;
static int64_t probe;
static uint64_t id[5];

static bool has_each(uint32_t tests, uint64_t e)
{
    for (uint32_t k = 0; k < KINDS; k++)
        if ((tests & (1u << k)) && !BRIDGE_HAS(slot[k], e))
            return (false);
    return (true);
}

static uint32_t count_rows(uint32_t q, uint32_t tests, uint32_t *passed)
{
    uint32_t table;
    uint32_t rows = 0;

    *passed = 0;
    for (uint32_t s = 0; s < BRIDGE_SPANS(q); s++) {
        table = BRIDGE_SPAN_TABLE(q, s);
        for (uint32_t r = 0; r < BRIDGE_ROWS(table); r++, rows++)
            *passed += has_each(tests, BRIDGE_ENTITY(table, r));
    }
    return (rows);
}

BRIDGE_FUNC(grow)
{
    const uint8_t carries[5] = { probe == 2 ? 8 : 1, 2, 3,
        probe == 5 ? 4 : 12, 4 };
    marked_t v = { 1 };

    frame++;
    for (uint32_t i = 0; frame == 1 && i < 5; i++) {
        id[i] = BRIDGE_SPAWN();
        for (uint32_t k = 0; k < KINDS; k++)
            if (carries[i] & (1u << k))
                BRIDGE_ATTACH(id[i], slot[k], v);
    }
    if (frame == 2 && probe == 3)
        BRIDGE_ATTACH(id[0], slot[A], v);
    if (frame == 3)
        BRIDGE_ATTACH(id[probe == 4 ? 1 : 0], slot[probe == 4 ? B : A],
            v);
    return (0);
}

BRIDGE_FUNC(changed)
{
    uint32_t passed;
    uint32_t rows = count_rows(query[0], 1u << A, &passed);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "changed", frame, rows);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "passed", frame, passed);
    return (0);
}

BRIDGE_FUNC(either)
{
    uint32_t passed;
    uint32_t rows = count_rows(query[1], 1u << B, &passed);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "either", frame, rows);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "passed", frame, passed);
    return (0);
}

BRIDGE_FUNC(lead)
{
    uint32_t passed;
    uint32_t rows = count_rows(query[2], (1u << S) | (1u << T), &passed);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "lead", frame, rows);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "passed", frame, passed);
    return (0);
}

static void add_old(void)
{
    bridge_system_statement_t s = { 48, 0, 3, 0, 4, 0, 0, 0, 0, 0, 0,
        BRIDGE_IDLE_RUN, BRIDGE_RUN_SHARED };

#if defined(BRIDGE_MODULE_NATIVE)
    s.name = bridge_native_put(BRIDGE_NATIVE_SELF, "old", 3);
    s.phase = bridge_native_put(BRIDGE_NATIVE_SELF, "look", 4);
    (void)BRIDGE_NATIVE_SELF->add_system(BRIDGE_NATIVE_SELF,
        bridge_native_put(BRIDGE_NATIVE_SELF, &s, sizeof(s)));
#else
    s.name = bridge_put("old", 3);
    s.phase = bridge_put("look", 4);
    (void)bridge_add_system(bridge_put(&s, sizeof(s)));
#endif
}

static void add_all(void)
{
    bridge_term_t t[2] = {{ 0, BRIDGE_READ, BRIDGE_CHANGED, 0 },
        { 0, BRIDGE_READ, BRIDGE_OR, 0 }};

    (void)BRIDGE_ADD_SYSTEM("grow", "grow", nullptr, 0, slot, KINDS,
        nullptr, 0);
    t[0].slot = slot[A];
    query[0] = BRIDGE_ADD_SYSTEM("changed", "look", t, 1, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[A], BRIDGE_READ, BRIDGE_OR, 0 };
    t[1].slot = slot[B];
    query[1] = BRIDGE_ADD_SYSTEM("either", "look", t, 2, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[S], BRIDGE_READ, BRIDGE_AND, 0 };
    t[1] = (bridge_term_t){ slot[T], BRIDGE_READ, BRIDGE_AND, 0 };
    query[2] = BRIDGE_ADD_SYSTEM("lead", "look", t, 2, nullptr, 0,
        nullptr, 0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
    slot[A] = BRIDGE_COMPONENT("game:A", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[B] = BRIDGE_COMPONENT("game:B", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[S] = BRIDGE_COMPONENT("game:S", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    slot[T] = BRIDGE_COMPONENT("game:T", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    if (probe == 1)
        add_old();
    add_all();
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

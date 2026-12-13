/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

enum { STAMP, PREFAB, KINDS };

static uint32_t slot[KINDS];
static uint32_t frame;
static int64_t probe;
static uint64_t source;
static uint64_t copy;
static uint32_t act_system;

static void declare_as(void);

static void declare_all(void)
{
    if (probe >= 3 && probe <= 6) {
        declare_as();
        return;
    }
    slot[STAMP] = probe == 1
        ? BRIDGE_COMPONENT_NO_COPY("game:Stamp", marked_t, BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_COMPONENT("game:Stamp", marked_t, BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    slot[PREFAB] = probe == 2
        ? BRIDGE_DECLARE_TAG("game:Prefab", BRIDGE_DELETE, BRIDGE_TABLE,
            BRIDGE_ON_DESTROY_REMOVE)
        : BRIDGE_DECLARE_TAG_NO_COPY("game:Prefab", BRIDGE_DELETE,
            BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
}

static void declare_as(void)
{
    slot[STAMP] = BRIDGE_DECLARE_AS(BRIDGE_STRUCT, "game:Stamp", marked_t,
        BRIDGE_DELETE, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE,
        probe == 3 ? BRIDGE_ON_CLONE_SKIP : BRIDGE_ON_CLONE_COPY);
    slot[PREFAB] = BRIDGE_DECLARE_TAG_AS("game:Prefab", BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE,
        probe == 5 ? BRIDGE_ON_CLONE_COPY : BRIDGE_ON_CLONE_SKIP);
}

static void add_raw(void)
{
    static const char name[] = "extra";
    static const char phase[] = "act";
    static const char none[] = "none";
#if defined(BRIDGE_MODULE_NATIVE)
    uint32_t at = BRIDGE_STATE(bridge_system_statement_t,
        sizeof(bridge_system_statement_t),
        bridge_native_put(BRIDGE_NATIVE_SELF, name, BRIDGE_TEXT_BYTES(name)),
        BRIDGE_TEXT_BYTES(name), probe == 9
        ? bridge_native_put(BRIDGE_NATIVE_SELF, phase, BRIDGE_TEXT_BYTES(phase))
        : bridge_native_put(BRIDGE_NATIVE_SELF, none, BRIDGE_TEXT_BYTES(none)),
        probe == 9 ? BRIDGE_TEXT_BYTES(phase) : BRIDGE_TEXT_BYTES(none),
        bridge_native_put(BRIDGE_NATIVE_SELF, slot, 0), 0,
        BRIDGE_PUT_SLOTS(slot, KINDS), KINDS,
        BRIDGE_PUT_SLOTS(&act_system, 1), 1, BRIDGE_IDLE_RUN,
        BRIDGE_RUN_SHARED);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "added", 0,
        BRIDGE_NATIVE_SELF->add_system(BRIDGE_NATIVE_SELF, at));
#else
    uint32_t at = BRIDGE_STATE(bridge_system_statement_t,
        sizeof(bridge_system_statement_t),
        bridge_put(name, BRIDGE_TEXT_BYTES(name)), BRIDGE_TEXT_BYTES(name),
        probe == 9 ? bridge_put(phase, BRIDGE_TEXT_BYTES(phase))
        : bridge_put(none, BRIDGE_TEXT_BYTES(none)),
        probe == 9 ? BRIDGE_TEXT_BYTES(phase) : BRIDGE_TEXT_BYTES(none),
        bridge_put(slot, 0), 0, BRIDGE_PUT_SLOTS(slot, KINDS), KINDS,
        BRIDGE_PUT_SLOTS(&act_system, 1), 1, BRIDGE_IDLE_RUN,
        BRIDGE_RUN_SHARED);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "added", 0, bridge_add_system(at));
#endif
}

static void look_at(void)
{
    uint64_t at = BRIDGE_LOCATION(source);
    uint32_t table = BRIDGE_LOCATION_TABLE(at);
    uint32_t row = BRIDGE_LOCATION_ROW(at);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "at is the location", frame,
        BRIDGE_AT(table, probe == 12 ? row + 1 : row) == at);
}

BRIDGE_FUNC(extra)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "extra ran", frame, 0);
    return (0);
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    frame++;
    if (frame == 1 && (probe == 7 || probe == 8))
        BRIDGE_LOG(BRIDGE_LOG_INFO, "room", frame, BRIDGE_HAS_ROOM(probe == 7
            ? 1u << 20 : (1u << 20) + 1) ? 1u : 0u);
    if (frame == 3 && (probe == 11 || probe == 12))
        look_at();
    if (frame == 1) {
        source = BRIDGE_SPAWN();
        BRIDGE_ATTACH(source, slot[STAMP], v);
        BRIDGE_ATTACH_ZEROED(source, slot[PREFAB]);
    }
    if (frame == 2)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", frame,
            BRIDGE_CLONE(&source, &copy, 1));
    if (frame == 3) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "copy and source have stamp",
            BRIDGE_HAS(slot[STAMP], copy), BRIDGE_HAS(slot[STAMP], source));
        BRIDGE_LOG(BRIDGE_LOG_INFO, "copy and source have prefab",
            BRIDGE_HAS(slot[PREFAB], copy), BRIDGE_HAS(slot[PREFAB], source));
    }
    return (0);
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
    declare_all();
    act_system = BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, slot, KINDS,
        nullptr, 0);
    if (probe == 9 || probe == 10)
        add_raw();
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

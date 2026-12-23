/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_DESCRIBE_H
    #define BRIDGE_WASM_DESCRIBE_H

    #if defined(BRIDGE_DESCRIBE_CUT_ROOM) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_DESCRIBE_CUT_ROOM is a cut of a test build only"
    #endif
    #if defined(BRIDGE_DESCRIBE_CUT_EDGE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_DESCRIBE_CUT_EDGE is a cut of a test build only"
    #endif

    #include "bridge_wasm_scratch.h"

    #ifdef BRIDGE_DESCRIBE_CUT_ROOM
constexpr bool BRIDGE_DESCRIBE_NO_ROOM = true;
    #else
constexpr bool BRIDGE_DESCRIBE_NO_ROOM = false;
    #endif
    #ifdef BRIDGE_DESCRIBE_CUT_EDGE
constexpr bool BRIDGE_DESCRIBE_NO_EDGE = true;
    #else
constexpr bool BRIDGE_DESCRIBE_NO_EDGE = false;
    #endif

typedef struct {
    const char *name;
    uint32_t name_len;
    uint32_t index;
    void *to;
    uint32_t room;
    uint32_t out;
} bridge_ask_t;

static inline uint32_t bridge_copy_description(bridge_ask_t *a)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);
    uint32_t name = a->name_len ? bridge_put_for(a->name, a->name_len,
        BRIDGE_CHECK_SCRATCH) : 0;
    uint32_t size;

    a->out = bridge_take_for(a->room, BRIDGE_CHECK_SCRATCH);
    size = bridge_describe(BRIDGE_STATE(bridge_lookup_t,
        sizeof(bridge_lookup_t), name, a->name_len, a->index, a->out,
        a->room));
    if (size && (size + (uint32_t)BRIDGE_DESCRIBE_NO_EDGE <= a->room
        || BRIDGE_DESCRIBE_NO_ROOM))
        acc_copy_from_private(a->to, a->out, size);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
    return (size);
}

static inline uint32_t bridge_find_type(const char *name, uint32_t name_len,
    uint32_t index)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);
    uint32_t at = name_len ? bridge_put_for(name, name_len,
        BRIDGE_CHECK_SCRATCH_FIND) : 0;
    uint32_t slot = bridge_find(BRIDGE_STATE(bridge_lookup_t,
        sizeof(bridge_lookup_t), at, name_len, index, 0, 0));

    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
    return (slot);
}

static inline uint32_t bridge_copy_queued(void *to, uint32_t room)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);
    uint32_t out = bridge_take_for(room, BRIDGE_CHECK_SCRATCH_QUEUED);
    uint32_t size = bridge_queued(out, room);

    if (size && size <= room)
        acc_copy_from_private(to, out, size);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
    return (size);
}

static inline const void *bridge_get_described(const bridge_ask_t *a,
    uint32_t at)
{
    return ((const uint8_t *)a->to + (at - a->out));
}

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_ROOM_H
    #define BRIDGE_WASM_ROOM_H

    #if defined(BRIDGE_SCRATCH_CUT_ROOM) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SCRATCH_CUT_ROOM is a cut of a test build only"
    #endif
    #if defined(BRIDGE_SCRATCH_CUT_EDGE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SCRATCH_CUT_EDGE is a cut of a test build only"
    #endif
    #if defined(BRIDGE_SCRATCH_CUT_ALIGN) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SCRATCH_CUT_ALIGN is a cut of a test build only"
    #endif
    #if defined(BRIDGE_SCRATCH_CUT_BASE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SCRATCH_CUT_BASE is a cut of a test build only"
    #endif

    #include "bridge_wasm_acc.h"

    #ifdef BRIDGE_SCRATCH_CUT_ROOM
constexpr bool BRIDGE_SCRATCH_NO_ROOM = true;
    #else
constexpr bool BRIDGE_SCRATCH_NO_ROOM = false;
    #endif
    #ifdef BRIDGE_SCRATCH_CUT_EDGE
constexpr bool BRIDGE_SCRATCH_NO_EDGE = true;
    #else
constexpr bool BRIDGE_SCRATCH_NO_EDGE = false;
    #endif
    #ifdef BRIDGE_SCRATCH_CUT_ALIGN
constexpr bool BRIDGE_SCRATCH_NO_ALIGN = true;
    #else
constexpr bool BRIDGE_SCRATCH_NO_ALIGN = false;
    #endif
    #ifdef BRIDGE_SCRATCH_CUT_BASE
constexpr bool BRIDGE_SCRATCH_NO_BASE = true;
    #else
constexpr bool BRIDGE_SCRATCH_NO_BASE = false;
    #endif

static inline uint32_t bridge_take_for(uint32_t len, uint32_t check)
{
    uint32_t used = (BRIDGE_HEADER(scratch_used)
        + (BRIDGE_SCRATCH_NO_ALIGN ? 0u : 7u)) & (BRIDGE_SCRATCH_NO_ALIGN
        ? ~0u : ~7u);
    uint32_t room = BRIDGE_HEADER(scratch_len);

    if (!BRIDGE_SCRATCH_NO_ROOM && (used > room || len > room - used
        || (BRIDGE_SCRATCH_NO_EDGE && len == room - used)))
        bridge_check_failed(check);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used + len);
    return ((BRIDGE_SCRATCH_NO_BASE ? 0u : BRIDGE_HEADER(scratch)) + used);
}

static inline uint32_t bridge_put_for(const void *bytes, uint32_t len,
    uint32_t check)
{
    uint32_t at = bridge_take_for(len, check);

    acc_copy_to_private(at, bytes, len);
    return (at);
}

#endif

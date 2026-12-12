/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_SCRATCH_H
    #define BRIDGE_WASM_SCRATCH_H

    #include "bridge_wasm_acc.h"

    #define BRIDGE_STATE(T, ...) bridge_put(&(T){ __VA_ARGS__ }, sizeof(T))
    #define BRIDGE_TEXT_BYTES(text) \
        (sizeof(char [_Generic(&(text), char (*)[sizeof(text)]: 1, \
            const char (*)[sizeof(text)]: 1, default: -1)]) * 0 \
            + sizeof(text) - 1)

static inline bool bridge_has_room(uint32_t bytes)
{
    return (BRIDGE_HEADER(changes_left) >= bytes);
}

static inline uint32_t bridge_take_scratch(uint32_t len)
{
    uint32_t used = (BRIDGE_HEADER(scratch_used) + 7u) & ~7u;
    uint32_t room = BRIDGE_HEADER(scratch_len);

    if (used > room || len > room - used)
        __builtin_trap();
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used + len);
    return (BRIDGE_HEADER(scratch) + used);
}

static inline void bridge_set_own_64(uint32_t at, uint64_t v)
{
    acc_set_own_32(at, (uint32_t)v);
    acc_set_own_32(at + 4u, (uint32_t)(v >> 32));
}

static inline uint32_t bridge_put(const void *bytes, uint32_t len)
{
    uint32_t at = bridge_take_scratch(len);

    acc_copy_to_private(at, bytes, len);
    return (at);
}

static inline uint32_t bridge_lend(const void *bytes, uint32_t len)
{
    uint32_t used = (BRIDGE_HEADER(scratch_used) + 7u) & ~7u;
    uint32_t room = BRIDGE_HEADER(scratch_len);

    if (used > room || len > room - used)
        __builtin_trap();
    acc_copy_to_private(BRIDGE_HEADER(scratch) + used, bytes, len);
    return (BRIDGE_HEADER(scratch) + used);
}

static inline void bridge_attach_sized(uint64_t id, uint32_t slot,
    const void *bytes, uint32_t len)
{
    uint32_t stride = len;

    if (slot < BRIDGE_HEADER(types))
        stride = acc_get_own_32(BRIDGE_HEADER(stride) + slot * 4u);
    if (stride != len)
        __builtin_trap();
    bridge_attach(id, slot, bridge_lend(bytes, len));
}

#endif

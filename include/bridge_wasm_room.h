/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_ROOM_H
    #define BRIDGE_WASM_ROOM_H

    #include "bridge_wasm_acc.h"

static inline uint32_t bridge_take_for(uint32_t len, uint32_t check)
{
    uint32_t used = (BRIDGE_HEADER(scratch_used) + 7u) & ~7u;
    uint32_t room = BRIDGE_HEADER(scratch_len);

    if (used > room || len > room - used)
        bridge_check_failed(check);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used + len);
    return (BRIDGE_HEADER(scratch) + used);
}

static inline uint32_t bridge_put_for(const void *bytes, uint32_t len,
    uint32_t check)
{
    uint32_t at = bridge_take_for(len, check);

    acc_copy_to_private(at, bytes, len);
    return (at);
}

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_MESSAGE_H
    #define BRIDGE_WASM_MESSAGE_H

    #include "bridge_wasm_observer.h"
    #include "bridge_wasm_scratch.h"

static inline void bridge_own_copy(void *to, uint32_t at, uint32_t size)
{
    for (uint32_t k = 0; k < size; k++)
        ((uint8_t *)to)[k] = (uint8_t)(acc_get_own_32(at + (k & ~3u))
            >> ((k & 3u) * 8u));
}

static inline void bridge_send_sized(uint32_t slot, const void *bytes,
    uint32_t len)
{
    uint32_t stride = len;

    if (slot < BRIDGE_HEADER(types))
        stride = acc_get_own_32(BRIDGE_HEADER(stride) + slot * 4u);
    if (stride != len)
        bridge_check_failed(BRIDGE_CHECK_SIZE);
    bridge_send(slot, bridge_lend(bytes, len));
}

static inline void *bridge_get_message(uint32_t observer, uint32_t i,
    void *to, uint32_t size)
{
    uint32_t at = bridge_get_list(observer);

    if (i >= acc_get_own_32(at))
        bridge_check_failed(BRIDGE_CHECK_MESSAGE);
    bridge_own_copy(to, acc_get_own_32(at + 4u) + i * size, size);
    return (to);
}

#endif

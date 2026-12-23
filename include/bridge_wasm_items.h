/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_ITEMS_H
    #define BRIDGE_WASM_ITEMS_H

    #include "bridge_wasm_scratch.h"

static inline bridge_items_t bridge_put_items(const void *items,
    uint32_t count, uint32_t size)
{
    uint64_t bytes = (uint64_t)count * size;

    return ((bridge_items_t){ bridge_put_for(items, bytes <= UINT32_MAX
        ? (uint32_t)bytes : UINT32_MAX, BRIDGE_CHECK_SCRATCH_LIST), count });
}

static inline bridge_text_t bridge_put_text(const char *bytes, uint32_t len)
{
    return ((bridge_text_t){ bridge_put_for(bytes, len,
        BRIDGE_CHECK_SCRATCH_LIST), len });
}

static inline void bridge_ask_resize(const bridge_resize_t *r)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);

    bridge_resize(bridge_put(r, sizeof(*r)));
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
}

#endif

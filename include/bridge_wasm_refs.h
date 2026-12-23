/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_REFS_H
    #define BRIDGE_WASM_REFS_H

    #include "bridge_wasm_describe.h"
    #include "bridge_wasm_span.h"

static inline uint64_t bridge_get_listed(uint32_t query, uint32_t i)
{
    uint32_t at = bridge_get_query(query);

    if (i >= acc_get_own_32(at))
        bridge_check_failed(BRIDGE_CHECK_LISTED);
    return (acc_get_own_64(acc_get_own_32(at + 4u) + i * 8u));
}

typedef struct {
    uint32_t slot;
    uint64_t target;
    uint64_t *to;
    uint32_t room;
} bridge_holders_ask_t;

static inline uint32_t bridge_copy_holders(const bridge_holders_ask_t *a)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);
    uint32_t out = bridge_take_for(a->room, BRIDGE_CHECK_SCRATCH_HOLDERS);
    uint32_t count = bridge_holders(BRIDGE_STATE(bridge_holders_t,
        sizeof(bridge_holders_t), a->slot, a->target, out, a->room));

    if (count && count <= a->room / 8u)
        acc_copy_from_private(a->to, out, count * 8u);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
    return (count);
}

static inline uint32_t bridge_copy_clone(const uint64_t *from, uint64_t *to,
    uint32_t count)
{
    uint32_t used = BRIDGE_HEADER(scratch_used);
    uint32_t bytes = count <= UINT32_MAX / 8u ? count * 8u : UINT32_MAX;
    uint32_t at = bridge_put_for(from, bytes, BRIDGE_CHECK_SCRATCH_CLONE);
    uint32_t out = bridge_take_for(bytes, BRIDGE_CHECK_SCRATCH_CLONE);
    uint32_t made = bridge_clone(BRIDGE_STATE(bridge_clone_t,
        sizeof(bridge_clone_t), count, at, out));

    if (made && made <= count)
        acc_copy_from_private(to, out, made * 8u);
    acc_set_own_32(offsetof(bridge_header_t, scratch_used), used);
    return (made);
}

#endif

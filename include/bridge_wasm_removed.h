/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_REMOVED_H
    #define BRIDGE_WASM_REMOVED_H

    #include "bridge_wasm_message.h"

typedef struct {
    uint32_t observer;
    uint32_t i;
    const bridge_term_t *terms;
    uint32_t count;
} bridge_wasm_removed_t;

static inline uint32_t bridge_get_removed(const bridge_wasm_removed_t *r,
    uint32_t k)
{
    uint32_t at = acc_get_own_32(bridge_get_trigger(r->observer, r->i)
        + (uint32_t)offsetof(bridge_trigger_t, removed));

    if (!at || k >= r->count)
        bridge_check_failed(BRIDGE_CHECK_REMOVED);
    return (at);
}

static inline bool bridge_removed_has(const bridge_wasm_removed_t *r,
    uint32_t k)
{
    uint32_t at = bridge_get_removed(r, k);

    return ((acc_get_own_64(at + k / 64u * 8u) >> (k % 64u)) & 1u);
}

static inline uint32_t bridge_term_bytes(const bridge_term_t *t)
{
    if (t->slot >= BRIDGE_HEADER(types))
        bridge_check_failed(BRIDGE_CHECK_SLOT);
    if ((1u << t->oper) & (1u << BRIDGE_NOT | 1u << BRIDGE_TARGET_NOT))
        return (0);
    return (acc_get_own_32(BRIDGE_HEADER(stride) + t->slot * 4u));
}

static inline void *bridge_removed_value(const bridge_wasm_removed_t *r,
    uint32_t k, void *to, uint32_t size)
{
    uint32_t at = bridge_get_removed(r, k);
    uint32_t off = (r->count + 63u) / 64u * 8u;

    for (uint32_t j = 0; j < k; j++)
        off = ((off + 7u) & ~7u) + bridge_term_bytes(r->terms + j);
    if (bridge_term_bytes(r->terms + k) != size)
        bridge_check_failed(BRIDGE_CHECK_SIZE);
    bridge_own_copy(to, at + ((off + 7u) & ~7u), size);
    return (to);
}

#endif

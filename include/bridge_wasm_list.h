/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_LIST_H
    #define BRIDGE_WASM_LIST_H

    #include "bridge_wasm_acc.h"

typedef struct {
    uint32_t slot;
    uint32_t field;
    uint32_t i;
} bridge_wasm_item_t;

static inline void *bridge_list_take(void *to, const bridge_wasm_item_t *at,
    uint64_t ab)
{
    acc_list_get(at->slot, ab, at->field,
        (uint64_t)(uintptr_t)to << 32 | at->i);
    return (to);
}

static inline void bridge_list_give(const void *from,
    const bridge_wasm_item_t *at, uint64_t ab)
{
    acc_list_set(at->slot, ab, at->field,
        (uint64_t)(uintptr_t)from << 32 | at->i);
}

static inline uint32_t bridge_text_copy(const bridge_wasm_item_t *at,
    uint64_t ab, char *to, uint32_t room)
{
    uint32_t len = acc_list_count(at->slot, ab, at->field);

    if (len <= room)
        acc_list_copy(at->slot, ab, at->field, (uint32_t)(uintptr_t)to);
    return (len);
}

#endif

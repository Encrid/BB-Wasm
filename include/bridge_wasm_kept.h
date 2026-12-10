/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_KEPT_H
    #define BRIDGE_WASM_KEPT_H

    #include "bridge_wasm_acc.h"
    #include "bridge_wasm_entity.h"

static inline int bridge_has_column(uint32_t slot, uint32_t table)
{
    return (acc_get_own_32(BRIDGE_HEADER(column_base)
        + (table * BRIDGE_HEADER(types) + slot) * 4u) != 0);
}

static inline int bridge_has(uint32_t slot, uint64_t id)
{
    uint32_t kind;

    if (slot >= BRIDGE_HEADER(types))
        return (0);
    kind = acc_get_own_32(BRIDGE_HEADER(kind) + slot * 4u);
    if (kind == BRIDGE_SINGLETON)
        return (acc_has(slot, (uint32_t)id));
    if (!bridge_is_alive(id))
        return (0);
    if (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE)
        return (bridge_has_column(slot,
            bridge_get_entity_table(acc_get_location(id))));
    return (acc_has(slot, (uint32_t)id));
}

#endif

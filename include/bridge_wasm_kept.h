/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_KEPT_H
    #define BRIDGE_WASM_KEPT_H

    #if defined(BRIDGE_KEPT_CUT_TABLE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_KEPT_CUT_TABLE is a cut of a test build only"
    #endif

    #include "bridge_wasm_acc.h"
    #include "bridge_wasm_entity.h"

    #ifdef BRIDGE_KEPT_CUT_TABLE
constexpr bool BRIDGE_KEPT_NO_TABLE = true;
    #else
constexpr bool BRIDGE_KEPT_NO_TABLE = false;
    #endif

static inline int bridge_has_column(uint32_t slot, uint32_t table)
{
    uint32_t row = BRIDGE_KEPT_NO_TABLE ? 0u : table;

    return (acc_get_own_32(BRIDGE_HEADER(column_base)
        + (row * BRIDGE_HEADER(types) + slot) * 4u) != 0);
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

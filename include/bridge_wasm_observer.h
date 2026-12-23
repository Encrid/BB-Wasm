/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_OBSERVER_H
    #define BRIDGE_WASM_OBSERVER_H

    #include "bridge_wasm_acc.h"

static inline uint32_t bridge_get_list(uint32_t observer)
{
    uint32_t at = BRIDGE_HEADER(observers);

    if (observer >= (BRIDGE_HEADER(column_base) - at) / sizeof(bridge_list_t))
        bridge_check_failed(BRIDGE_CHECK_OBSERVER);
    return (at + observer * (uint32_t)sizeof(bridge_list_t));
}

static inline uint32_t bridge_get_trigger_count(uint32_t observer)
{
    return (acc_get_own_32(bridge_get_list(observer)));
}

static inline uint32_t bridge_get_trigger(uint32_t observer, uint32_t i)
{
    uint32_t at = bridge_get_list(observer);

    if (i >= acc_get_own_32(at))
        bridge_check_failed(BRIDGE_CHECK_TRIGGER);
    return (acc_get_own_32(at + 4u) + i * (uint32_t)sizeof(bridge_trigger_t));
}

static inline uint64_t bridge_get_trigger_id(uint32_t trigger)
{
    return (acc_get_own_64(trigger
        + (uint32_t)offsetof(bridge_trigger_t, id)));
}

static inline uint32_t bridge_get_trigger_events(uint32_t trigger)
{
    return (acc_get_own_32(trigger
        + (uint32_t)offsetof(bridge_trigger_t, events)));
}

#endif

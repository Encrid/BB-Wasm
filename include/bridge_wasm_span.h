/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_SPAN_H
    #define BRIDGE_WASM_SPAN_H

    #include "bridge_wasm_acc.h"

static inline uint32_t bridge_get_query(uint32_t query)
{
    uint32_t at = BRIDGE_HEADER(queries);

    if (query >= (BRIDGE_HEADER(observers) - at) / sizeof(bridge_query_t))
        bridge_check_failed(BRIDGE_CHECK_QUERY);
    return (at + query * (uint32_t)sizeof(bridge_query_t));
}

static inline uint32_t bridge_get_span_count(uint32_t query)
{
    return (acc_get_own_32(bridge_get_query(query)));
}

static inline uint32_t bridge_get_span(uint32_t query, uint32_t i)
{
    uint32_t at = bridge_get_query(query);

    if (i >= acc_get_own_32(at))
        bridge_check_failed(BRIDGE_CHECK_SPAN);
    return (acc_get_own_32(at + 4u) + i * BRIDGE_SPAN_SIZE);
}

static inline uint32_t bridge_get_span_table(uint32_t span)
{
    return (acc_get_own_32(span));
}

static inline uint32_t bridge_get_rows(uint32_t span)
{
    return (acc_get_rows(bridge_get_span_table(span)));
}

#endif

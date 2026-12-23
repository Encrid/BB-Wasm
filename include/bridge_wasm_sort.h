/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_SORT_H
    #define BRIDGE_WASM_SORT_H

    #include "bridge_wasm_sort_key.h"

static inline bool bridge_is_before(uint32_t a, uint32_t b,
    bridge_compare_t compare)
{
    uint64_t ia = acc_get_own_64(a + 8u);
    uint64_t ib = acc_get_own_64(b + 8u);
    int32_t c = compare ? compare(ia, ib) : 0;

    if (c != 0)
        return (c < 0);
    if (acc_get_own_64(a) != acc_get_own_64(b))
        return (acc_get_own_64(a) < acc_get_own_64(b));
    return (ia < ib);
}

static inline void bridge_swap_records(uint32_t a, uint32_t b)
{
    uint64_t key = acc_get_own_64(a);
    uint64_t id = acc_get_own_64(a + 8u);

    bridge_set_own_64(a, acc_get_own_64(b));
    bridge_set_own_64(a + 8u, acc_get_own_64(b + 8u));
    bridge_set_own_64(b, key);
    bridge_set_own_64(b + 8u, id);
}

static inline void bridge_sift(uint32_t base, uint32_t at, uint32_t end,
    bridge_compare_t compare)
{
    uint32_t child = at * 2u + 1u;

    while (child < end) {
        if (child + 1u < end && bridge_is_before(base + child * 16u,
            base + child * 16u + 16u, compare))
            child++;
        if (!bridge_is_before(base + at * 16u, base + child * 16u, compare))
            return;
        bridge_swap_records(base + at * 16u, base + child * 16u);
        at = child;
        child = at * 2u + 1u;
    }
}

static inline bridge_sorted_t bridge_sort(uint32_t query,
    const bridge_sort_key_t *k, bridge_compare_t compare)
{
    bridge_sorted_t s = bridge_collect(query, k);
    uint32_t end = s.count;
    uint32_t at = s.count / 2u;

    while (at > 0)
        bridge_sift(s.at, --at, end, compare);
    while (end > 1) {
        end--;
        bridge_swap_records(s.at, s.at + end * BRIDGE_SORT_RECORD);
        bridge_sift(s.at, 0, end, compare);
    }
    return (s);
}

static inline uint64_t bridge_get_sorted(bridge_sorted_t s, uint32_t i)
{
    uint64_t at = (uint64_t)s.at + (uint64_t)i * BRIDGE_SORT_RECORD;
    uint32_t scratch = BRIDGE_HEADER(scratch);

    if (i >= s.count || s.at < scratch || at + BRIDGE_SORT_RECORD
        > (uint64_t)scratch + BRIDGE_HEADER(scratch_len))
        bridge_check_failed(BRIDGE_CHECK_SORTED);
    return (acc_get_own_64((uint32_t)at + 8u));
}

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_SORT_KEY_H
    #define BRIDGE_WASM_SORT_KEY_H

    #include "bridge_wasm_scratch.h"
    #include "bridge_wasm_span.h"

    #define BRIDGE_SORT_KIND(v) _Generic((v), \
        float: BRIDGE_SORT_FLOAT, double: BRIDGE_SORT_FLOAT, \
        char: BRIDGE_SORT_SIGNED, signed char: BRIDGE_SORT_SIGNED, \
        short: BRIDGE_SORT_SIGNED, int: BRIDGE_SORT_SIGNED, \
        long: BRIDGE_SORT_SIGNED, long long: BRIDGE_SORT_SIGNED, \
        bool: BRIDGE_SORT_UNSIGNED, unsigned char: BRIDGE_SORT_UNSIGNED, \
        unsigned short: BRIDGE_SORT_UNSIGNED, unsigned: BRIDGE_SORT_UNSIGNED, \
        unsigned long: BRIDGE_SORT_UNSIGNED, \
        unsigned long long: BRIDGE_SORT_UNSIGNED)

static constexpr uint32_t BRIDGE_SORT_RECORD = 16;

typedef struct {
    uint32_t at;
    uint32_t count;
} bridge_sorted_t;

typedef struct {
    uint32_t slot;
    uint32_t field;
    uint32_t width;
    uint32_t kind;
} bridge_sort_key_t;

typedef int32_t (*bridge_compare_t)(uint64_t a, uint64_t b);

enum bridge_sort_kind : uint32_t {
    BRIDGE_SORT_UNSIGNED,
    BRIDGE_SORT_SIGNED,
    BRIDGE_SORT_FLOAT
};

static inline uint64_t bridge_order_key(uint64_t v, uint32_t width,
    uint32_t kind)
{
    uint32_t shift = 64u - width * 8u;

    if (kind == BRIDGE_SORT_FLOAT && width == 4)
        return (v >> 31 ? ~v & 0xffffffffu : v | 0x80000000u);
    if (kind == BRIDGE_SORT_FLOAT)
        return (v >> 63 ? ~v : v | (uint64_t)1 << 63);
    if (kind == BRIDGE_SORT_SIGNED)
        return ((uint64_t)((int64_t)(v << shift) >> shift)
            ^ (uint64_t)1 << 63);
    return (v);
}

static inline uint64_t bridge_read_width(const bridge_sort_key_t *k,
    uint64_t ab)
{
    if (k->width == 1)
        return (acc_get_u8(k->slot, ab, k->field));
    if (k->width == 2)
        return (acc_get_u16(k->slot, ab, k->field));
    if (k->width == 4)
        return (acc_get_32(k->slot, ab, k->field));
    return (acc_get_64(k->slot, ab, k->field));
}

static inline uint64_t bridge_read_key(const bridge_sort_key_t *k,
    uint32_t table, uint32_t row)
{
    uint64_t ab = ((uint64_t)table << 32) | row;
    uint32_t kind;

    if (k->slot >= BRIDGE_HEADER(types))
        bridge_check_failed(BRIDGE_CHECK_SLOT);
    kind = acc_get_own_32(BRIDGE_HEADER(kind) + k->slot * 4u);
    if (kind != BRIDGE_TABLE && kind != BRIDGE_TOGGLE)
        ab = acc_get_entity(table, row);
    return (bridge_order_key(bridge_read_width(k, ab), k->width, k->kind));
}

static inline uint32_t bridge_put_rows(const bridge_sort_key_t *k,
    uint32_t table, uint32_t at)
{
    uint32_t rows = acc_get_rows(table);
    uint32_t row = 0;

    while (row < rows) {
        bridge_set_own_64(at, k ? bridge_read_key(k, table, row) : 0);
        bridge_set_own_64(at + 8u, acc_get_entity(table, row));
        at += BRIDGE_SORT_RECORD;
        row++;
    }
    return (at);
}

static inline bridge_sorted_t bridge_collect(uint32_t query,
    const bridge_sort_key_t *k)
{
    uint32_t spans = bridge_get_span_count(query);
    uint32_t count = 0;
    uint32_t at;
    uint32_t next;
    uint32_t i = 0;

    while (i < spans)
        count += bridge_get_rows(bridge_get_span(query, i++));
    at = bridge_take_for(count * BRIDGE_SORT_RECORD, BRIDGE_CHECK_SORT);
    next = at;
    i = 0;
    while (i < spans)
        next = bridge_put_rows(k, bridge_get_span_table(bridge_get_span(query,
            i++)), next);
    return ((bridge_sorted_t){ at, count });
}

#endif

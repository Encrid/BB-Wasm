/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "bridge_abi.h"
#include "twin_direct.h"
#include "twin_gen.h"

static const uint32_t BOUND_COUNTS[6] = { 0, 1, 2, 3, 8, 0xFFFF };

/* Gives one of the values, or a random number of 16 bits for one pick more. */
static uint32_t pick(uint64_t *s, const uint32_t *values, uint32_t count)
{
    uint32_t k = (uint32_t)(twin_gen_next(s) % (count + 1u));

    return (k < count ? values[k] : (uint16_t)twin_gen_next(s));
}

/*
** The rule of the bound: the rows of TWIN_BOUND_ROWS that one slice walks. A
** header of 148 bytes has no slice, so its call walks all the rows. A count
** of 0, or a slice that is not below the count, walks no row.
*/
static int32_t bound_rule(uint32_t size, bridge_slice_t s)
{
    if (size != BRIDGE_HEADER_SPLIT)
        return ((int32_t)TWIN_BOUND_ROWS);
    if (!s.slices || s.slice >= s.slices)
        return (0);
    return ((int32_t)(TWIN_BOUND_ROWS * (s.slice + 1u) / s.slices
        - TWIN_BOUND_ROWS * s.slice / s.slices));
}

/* Lends the header and the slice, calls init and rows, and gives the rows. */
static int32_t walk(twin_direct_t *t, uint32_t size, bridge_slice_t s,
    backend_err_t *err)
{
    backend_instance_t *i;
    backend_func_t *init;
    backend_func_t *rows;
    int32_t status = -1;
    int32_t walked = -1;

    memcpy(t->block + BRIDGE_SLICE_AT, &s, sizeof(s));
    i = twin_lend(t, BRIDGE_PRIVATE, size, err);
    init = i ? t->api.instance_get_func(i, "init", err) : nullptr;
    rows = init ? t->api.instance_get_func(i, "rows", err) : nullptr;
    if (rows && !t->api.call(init, &status, err) && !status)
        t->api.call(rows, &walked, err);
    if (i)
        t->api.instance_destroy(i);
    return (walked);
}

static bool bound_one(twin_direct_t *t, uint64_t *s, uint64_t seed,
    uint32_t i)
{
    backend_err_t err = {};
    uint32_t size = twin_gen_next(s) % 4 ? BRIDGE_HEADER_SPLIT
        : (uint32_t)sizeof(bridge_header_t);
    uint32_t count = pick(s, BOUND_COUNTS, 6);
    uint32_t around[6] = { 0, 1, count - 1u, count, count + 1u, 0xFFFF };
    bridge_slice_t slice = { (uint16_t)pick(s, around, 6), (uint16_t)count };
    int32_t walked = walk(t, size, slice, &err);
    int32_t rule = bound_rule(size, slice);

    if (walked != rule)
        printf("seed %llu instance %u: header %u, slice %u of %u: the rule "
            "walks %d rows, the backend walks %d %s\n",
            (unsigned long long)seed, i, size, slice.slice, slice.slices,
            rule, walked, err.text);
    return (walked == rule);
}

void twin_bound(twin_direct_t *t, uint64_t seed)
{
    uint64_t s = seed;
    uint32_t held = 0;

    for (uint32_t i = 0; i < TWIN_DIRECT_GEN; i++)
        held += bound_one(t, &s, seed, i);
    printf("the bound rule %s for seed %llu: %u instances\n",
        held == TWIN_DIRECT_GEN ? "held" : "failed",
        (unsigned long long)seed, TWIN_DIRECT_GEN);
}

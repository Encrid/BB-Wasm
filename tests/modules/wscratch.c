/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "wasm_idle.h"

/*
** Takes and lends scratch as the setting "ops" states, so that the rule of
** tests/rules/scratch_rule.c can compare each offset to its model. An op of
** WSCRATCH_TAKE_MOST or less above 0 takes that many bytes, 0 takes what is
** left, -1 takes 1 byte more than is left, and -2 - k lends k bytes.
** WSCRATCH_SKIP does nothing. With each op WSCRATCH_SKIP, init answers 1 more
** than what is left. Else it answers 1 more than a sum of the offsets of the
** ops from the start of what was left, unless a take traps.
*/

constexpr int64_t WSCRATCH_SKIP = -100000;

static uint64_t bytes[64];
static uint8_t source[1024];

static uint32_t free_at(void)
{
    return ((BRIDGE_HEADER(scratch_used) + 7u) & ~7u);
}

static uint32_t left(void)
{
    uint32_t used = free_at();
    uint32_t room = BRIDGE_HEADER(scratch_len);

    return (used > room ? 0 : room - used);
}

static uint32_t run_op(int64_t op)
{
    if (op > 0)
        return (bridge_take_scratch((uint32_t)op));
    if (op == 0)
        return (bridge_take_scratch(left()));
    if (op == -1)
        return (bridge_take_scratch(left() + 1u));
    return (bridge_lend(source, (uint32_t)(-2 - op)));
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_given_copy_t c = { bytes, sizeof(bytes), 0, 0 };
    const bridge_given_t *ops;
    const bridge_given_value_t *items;
    uint32_t start;
    uint32_t h = 2166136261u;
    uint32_t done = 0;

    (void)bridge_copy_given(&c);
    ops = bridge_find_given(&c, "ops", 3);
    if (!ops || ops->kind != BRIDGE_GIVEN_LIST)
        return (1);
    items = bridge_get_given_at(&c, ops->v.list.at);
    start = BRIDGE_HEADER(scratch) + free_at();
    for (uint32_t i = 0; i < ops->v.list.count; i++) {
        if (items[i].i == WSCRATCH_SKIP)
            continue;
        h = (h ^ (run_op(items[i].i) - start)) * 16777619u;
        done++;
    }
    if (!done)
        return ((int)(left() + 1u));
    return ((int)((h & 0x3fffffffu) + 1u));
}
